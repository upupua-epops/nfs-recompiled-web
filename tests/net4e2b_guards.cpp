#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e2b/observe.h"
int main(){
 using namespace net4e2b;unsigned checks=0;
 for(U n=0;n<=9;++n)for(bool host:{false,true}){
  assert(arguments(0x4c56c7,30,8,853,n)==(n>2&&n<=8));++checks;
  for(U site:{0x49acb1u,0x49bb07u,0x4c588du,0x4c59f0u,0x4c58afu,0x4c5a0cu,0x4c556eu,0xdeadbeefu}){assert(!arguments(site,30,8,853,n));++checks;}
  assert(!arguments(0x4c56c7,20,8,853,n));assert(!arguments(0x4c56c7,30,9,853,n));assert(!arguments(0x4c56c7,30,8,0,n));checks+=3;
  assert(rolePc(host,host?0x4a6ab0:0x4a6b87));assert(!rolePc(host,host?0x4a6b87:0x4a6ab0));assert(!rolePc(host,0x4c56c7));checks+=3;
  for(U peer=0;peer<=9;++peer){assert(hostPeer(n,peer)==(n>2&&n<=8&&peer>0&&peer<n));++checks;}
 }
 const Order good{8,853,853,1,853,853,1,853};assert(nativeOrder(good));++checks;
 for(unsigned j=0;j<8;++j){auto bad=good;switch(j){case 0:bad.phase=9;break;case 1:bad.target=0;break;case 2:bad.savedTarget=852;break;case 3:bad.pending=0;break;case 4:bad.publishedTarget=852;break;case 5:bad.previousTarget=852;break;case 6:bad.disabled=0;break;case 7:bad.consumed=852;break;}assert(!nativeOrder(bad));++checks;}
 assert(pending(true,0,0,0));assert(!pending(true,1,0,0));assert(!pending(true,0,8,0));assert(pending(false,0,0,0));assert(!pending(false,0,0,8));checks+=5;
 net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};assert(net4d3::rejection(all)==0);++checks;
 for(unsigned j=0;j<11;++j){auto bad=all;bool* values[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*values[j]=false;assert(net4d3::rejection(bad)==j+1);++checks;}
 for(U n:{3u,4u,8u})for(U local=0;local<n;++local){net4d3::Identity i;i.count=n;i.local=local;i.slots.fill(-1);for(U j=0;j<n;++j)i.slots[j]=int16_t(j);assert(net4d3::members(i,i,local==0));auto changed=i;changed.slots[0]=1;assert(!net4d3::members(changed,i,local==0));checks+=2;}
 std::printf("NET4E2B-GUARDS checks=%u; synthetic contract facts only; no native Runtime8 execution\n",checks);
}
