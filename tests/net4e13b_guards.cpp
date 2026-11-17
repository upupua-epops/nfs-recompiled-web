#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e13b/observe.h"
int main(){
 using namespace net4e13b;unsigned checks=0;
 for(U n=0;n<=9;++n)for(bool host:{false,true})for(U action=0;action<=5;++action){
  assert(arguments(0x4c594c,20,11,n,host,action)==(n==2&&host&&action==3));++checks;
  for(U site:{0x4c5991u,0x4c590cu,0x4c556eu,0x4c58afu,0x4c5a0cu,0xdeadbeefu}){assert(!arguments(site,20,11,n,host,action));++checks;}
  for(U phase:{0u,1u,7u,8u,9u,32u,33u}){assert(!arguments(0x4c594c,20,phase,n,host,action));++checks;}
  for(U timeout:{0u,19u,21u,120u}){assert(!arguments(0x4c594c,timeout,11,n,host,action));++checks;}
 }
 for(U gate:{0u,1u,11u})for(U ack:{0u,1u,7u,9u,11u,32u}){assert(pending(gate,ack)==(gate==0&&ack!=11));++checks;}
 net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};assert(net4d3::rejection(all)==0);++checks;
 for(unsigned j=0;j<11;++j){auto bad=all;bool* v[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*v[j]=false;assert(net4d3::rejection(bad)==j+1);++checks;}
 // Architectural cancellation is a runtime flag; architecture is never restored over it.
 x86::CPU before{};auto after=before;after.terminate=true;
 assert(net4d3::sameArchitecturalCPU(before,after));after.eax=1;assert(!net4d3::sameArchitecturalCPU(before,after));checks+=2;
 assert(!current&&!handingOff);assert(calls==0&&exits==0&&handoffs==0);checks+=2;
 std::printf("NET4E13B-GUARDS checks=%u; predicates only; no guest state/ACK writes; E13 world NOT_REPRODUCIBLE\n",checks);
}
