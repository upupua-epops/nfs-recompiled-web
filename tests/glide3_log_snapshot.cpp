#include "../experiments/modern-glide3/race_snapshot.h"
#include <cassert>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
int main(){
    driver_glide3::RaceSnapshot<16384> s;
    assert(std::strstr(s.read(),"pending publication") && s.readStatus()==1);
    assert(s.publish("old coherent",12));assert(std::strcmp(s.read(),"old coherent")==0 && s.readStatus()==0);
    std::mutex mutex;std::condition_variable changed;bool entered=false,released=false;
    const std::string large(16000,'X');
    std::thread writer([&]{assert(s.publish(large.data(),large.size(),[&]{
        std::unique_lock<std::mutex> lock(mutex);entered=true;changed.notify_all();changed.wait(lock,[&]{return released;});
    }));});
    {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return entered;});}
    // Writer is deliberately paused inside publication, not a sleep/timing race.
    // Every read must return immediately, with the previous complete text.
    for(unsigned i=0;i<1000;++i)assert(std::strcmp(s.read(),"old coherent")==0 && s.readStatus()==2);
    {std::lock_guard<std::mutex> lock(mutex);released=true;}changed.notify_all();writer.join();
    assert(std::strcmp(s.read(),large.c_str())==0 && s.readStatus()==0);
    const auto previous=s.read();const std::string oversized(16384,'Y');
    assert(!s.publish(oversized.data(),oversized.size()) && s.publicationFailures()==1);
    assert(std::strcmp(s.read(),previous)==0 && s.readStatus()==3);
    assert(s.publish("recovered",9));assert(std::strcmp(s.read(),"recovered")==0 && s.readStatus()==0);
    std::cout<<"RACE-SNAPSHOT-PASS: active writer interleaving, coherent fallback, bounded large publication, overflow retained/error, recovery; no VM/malloc/read wait\n";
}
