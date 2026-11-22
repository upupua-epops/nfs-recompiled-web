#include "witness.h"
#include <cassert>

int main(){
    using namespace net4g6d5;
    assert(event(nullptr,0x4c566d)==0);
    capture=false;
    net4e12p::enabled=true;
    assert(event(nullptr,0x4c566d)==0);
    auto& h=history[0];
    net4e12p::threads[0].host=12; // diagnostic metadata fixture only
    for(Q ordinal=1;ordinal<=Capacity+3;++ordinal){
        std::array<Q,20> row{};
        row[0]=ordinal;
        row[1]=ordinal+100;
        row[9]=77; // operation ID shared by diagnostic records
        row[16]=2;
        h.records[(ordinal-1)%Capacity].put(row);
        h.count=ordinal;
    }
    const auto before=snapshot();
    assert(before.find("\"hostThread\":11")!=std::string::npos);
    assert(before.find("\"overwritten\":3")!=std::string::npos);
    assert(before.find("[1,101,")==std::string::npos);
    assert(before.find("[4,104,")!=std::string::npos);
    assert(before.find("[51,151,")!=std::string::npos);
    assert(before.find(",77,0,0,0,0,0,0,2,")!=std::string::npos);
    auto& last=h.records[(h.count-1)%Capacity];
    ++last.version; // stand-in for a writer mid-publication
    assert(snapshot().find("\"incoherent\":1")!=std::string::npos);
    std::puts("NET4G6D5-WITNESS-PASS retained=48 overwritten=3 incoherent=1 disabled=1");
}
