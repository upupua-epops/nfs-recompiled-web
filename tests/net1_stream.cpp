#include "../experiments/net1/stream.h"
#include <cassert>
#include <future>
#include <iostream>
int main(){
 using namespace net1;Transport a,b;a.receive({Ready,0,0x0100000a,0,{}});b.receive({Ready,0,0x0200000a,0,{}});
 auto x=a.create(),y=b.create();x->state=y->state=Established;
 std::deque<Message> ab,ba;
 a.wire=[&](Message m){assert(a.mutex.try_lock());a.mutex.unlock();m.id=y->id;ab.push_back(std::move(m));};
 b.wire=[&](Message m){assert(b.mutex.try_lock());b.mutex.unlock();m.id=x->id;ba.push_back(std::move(m));};
 auto deliver=[](auto& queue,Transport& t){while(!queue.empty()){auto m=queue.front();queue.pop_front();auto bytes=m.encode();Message decoded;assert(Message::decode(bytes.data(),bytes.size(),decoded));t.receive(decoded);}};
 std::vector<uint8_t> data(Window);for(size_t i=0;i<data.size();++i)data[i]=uint8_t(i*31);
 for(unsigned i=0;i<4;++i)assert(a.send(x,data.data()+i*Chunk,Chunk)==Chunk);
 assert(a.send(x,data.data(),1)==-10035);deliver(ab,b);
 std::vector<uint8_t> out;assert(b.recv(y,out,17,true)==17);assert(out==std::vector<uint8_t>(data.begin(),data.begin()+17));assert(ba.empty());
 assert(b.recv(y,out,17,false)==17);deliver(ba,a);assert(x->outstanding==Window-17);
 assert(a.send(x,data.data(),100)==17);deliver(ab,b);
 std::vector<uint8_t> all;while(!y->received.empty()){assert(b.recv(y,out,123,false)>0);all.insert(all.end(),out.begin(),out.end());}
 std::vector<uint8_t> expected(data.begin()+17,data.end());expected.insert(expected.end(),data.begin(),data.begin()+17);assert(all==expected);deliver(ba,a);assert(x->outstanding==0);
 b.receive({Fin,y->id,0,0,{}});assert(b.recv(y,out,1,false)==0);
 assert(b.send(y,data.data(),1)==1); // half-close keeps reverse direction
 a.disconnected();assert(a.send(x,data.data(),1)==-10054);
 auto old=x->id;a.close(x);auto fresh=a.create();assert(fresh->id!=old);assert(x->state==Closed);
 Transport invalid;invalid.wire=[](const Message&){};auto bad=invalid.create();bad->state=Established;invalid.receive({Credit,bad->id,1,0,{}});assert(invalid.dead&&bad->error==10054);
 Message decoded;auto bytes=Message{Data,1,0,0,{1,2,3}}.encode();assert(!Message::decode(bytes.data(),bytes.size()-1,decoded));bytes[0]=0;assert(!Message::decode(bytes.data(),bytes.size(),decoded));
 Transport waiting;waiting.wire=[](const Message&){};auto s=waiting.create();s->state=Established;
 std::promise<void> admitted;auto signal=admitted.get_future();
 auto worker=std::async(std::launch::async,[&]{std::unique_lock<std::mutex> l(waiting.mutex);auto rev=waiting.revision;admitted.set_value();waiting.changed.wait(l,[&]{return waiting.revision!=rev;});return s->error;});
 signal.get();waiting.disconnected();assert(worker.get()==10054);
 Transport binding;binding.receive({Ready,0,0x0200000a,0,{}});binding.wire=[](const Message&){};
 auto p=binding.create(),q=binding.create();
 assert(binding.bind(p,0x0100000a,9803)==-10049&&p->state==Fresh);
 assert(binding.bind(p,0,0)==0&&p->port==49152&&p->state==Bound);
 assert(binding.bind(p,0,0)==-10022);assert(binding.bind(q,0,p->port)==-10048&&q->state==Fresh);
 assert(binding.bind(q,0,0)==0&&q->port==49153);
 Message request;bool nb=true;p->nonblocking=true;
 assert(binding.beginConnect(p,0x0100000a,9803,request,nb)==0&&nb);
 assert(request.bytes==std::vector<uint8_t>({0,192}));
 assert(binding.beginConnect(p,0x0100000a,9803,request,nb)==-10037);
 binding.receive({Connected,p->id,49152,0,{}});assert(p->state==Established);
 binding.close(p);auto reused=binding.create();assert(binding.bind(reused,0,49152)==0);
 auto badEvent=binding.create();assert(binding.beginConnect(badEvent,0x0100000a,9803,request,nb)==0);
 binding.receive({Connected,badEvent->id,uint32_t(badEvent->port+1),0,{}});assert(binding.dead);
 std::cout<<"NET1-STREAM-PASS: exact bytes, fragmentation, partial/peek, bounded credits/backpressure, half-close/EOF, errors, stale IDs and synchronized wakeup; no native EA handshake claimed\n";
}
