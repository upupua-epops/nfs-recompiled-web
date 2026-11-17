#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e4/observe.h"
int main(){
 using namespace net4e4;unsigned checks=0;
 for(U n=0;n<=9;++n)for(bool host:{false,true}){
  assert(arguments(0x4c588d,20,9,n,host)==(host&&n>2&&n<=8));++checks;
  for(U site:{0x49acb1u,0x4c56c7u,0x4c59f0u,0x4c58afu,0x4c5a0cu,0x4c556eu,0xdeadbeefu}){assert(!arguments(site,20,9,n,host));++checks;}
  for(U phase:{1u,7u,8u,10u,15u,16u,32u}){assert(!arguments(0x4c588d,20,phase,n,host));++checks;}
  assert(!arguments(0x4c588d,19,9,n,host));assert(!arguments(0x4c588d,21,9,n,host));checks+=2;
 }
 for(U gate=0;gate<3;++gate)for(U ack:{0u,1u,8u,9u,10u}){assert(pending(gate,ack)==(gate==0&&ack!=9));++checks;}
 for(U phase:{0u,1u,8u,9u,15u})for(U pause:{0u,1u,2u})for(U disabled:{0u,1u,2u}){assert(nativeOrder(phase,pause,disabled)==(phase==9&&pause==1&&disabled==1));++checks;}
 net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};assert(net4d3::rejection(all)==0);++checks;
 for(unsigned j=0;j<11;++j){auto bad=all;bool* v[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*v[j]=false;assert(net4d3::rejection(bad)==j+1);++checks;}
 for(U n:{3u,4u,8u}){net4d3::Identity i;i.count=n;i.local=0;i.slots.fill(-1);for(U j=0;j<n;++j)i.slots[j]=int16_t(j);assert(net4d3::members(i,i,true));++checks;for(U j=0;j<n;++j){auto stale=i;stale.slots[j]=-1;assert(!net4d3::members(stale,i,true));++checks;}}
 // Scope-free dispatch and N=2 remain explicit fallback, verified by native component tests.
 std::printf("NET4E4-GUARDS checks=%u; scalar positive/negative guard contracts; not native HOST9 execution\n",checks);
}
