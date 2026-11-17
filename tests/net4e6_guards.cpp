#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e6/observe.h"
int main(){
 using namespace net4e6;unsigned checks=0;
 for(U n=0;n<=9;++n)for(bool host:{false,true}){
  assert(arguments(0x4c5a0c,20,1,n,host)==(!host&&n>2&&n<=8));++checks;
  for(U site:{0x49acb1u,0x4c56c7u,0x4c588du,0x4c59f0u,0x4c58afu,0x4c556eu,0xdeadbeefu}){assert(!arguments(site,20,1,n,host));++checks;}
  for(U phase:{0u,7u,8u,9u,15u,16u,32u}){assert(!arguments(0x4c5a0c,20,phase,n,host));++checks;}
  assert(!arguments(0x4c5a0c,19,1,n,host));assert(!arguments(0x4c5a0c,21,1,n,host));checks+=2;
 }
 for(U request:{0u,1u,8u,9u,12u}){assert(pending(request)==(request!=1));++checks;}
 for(U phase:{0u,1u,8u,9u})for(U pause:{0u,1u,2u})for(U disabled:{0u,1u,2u})for(U control:{0u,1u}){assert(nativeOrder(phase,pause,disabled,control)==(phase==1&&pause==1&&disabled==1&&control==0));++checks;}
 for(unsigned mask=0;mask<64;++mask){const ChainFacts f{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),bool(mask&16),bool(mask&32)};assert(complete(f)==(mask==63));++checks;}
 net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};assert(net4d3::rejection(all)==0);++checks;
 for(unsigned j=0;j<11;++j){auto bad=all;bool* v[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*v[j]=false;assert(net4d3::rejection(bad)==j+1);++checks;}
 // Host-side provenance model only: these pointers are compared, never dereferenced.
 x86::CPU c{};c.efs=0x123400;c.ebp=0x800100;c.esp=0x800080;
 auto* app=reinterpret_cast<win32::WinApplication*>(uintptr_t(1));pauseEpoch=2;
 Predecessor p;p.app=app;p.cpu=&c;p.fs=c.efs;p.outerFrame=c.ebp;p.stack=c.esp;p.owner=SDL_GetCurrentThreadID();p.pause=2;
 assert(outerMatches(p,app,c));++checks;
 for(unsigned j=0;j<7;++j){auto bad=p;switch(j){case 0:bad.app=nullptr;break;case 1:bad.cpu=nullptr;break;case 2:bad.fs=0;break;case 3:bad.owner=0;break;case 4:bad.pause=1;break;case 5:bad.outerFrame=0;break;case 6:bad.stack=0;break;}assert(!outerMatches(bad,app,c));++checks;}
 const auto copy=c;assert(!matches(p,app,copy));++checks;pauseEpoch=3;assert(!matches(p,app,c));++checks;
 for(U n:{3u,4u,8u})for(U local=1;local<n;++local){net4d3::Identity i;i.count=n;i.local=local;i.slots.fill(-1);for(U j=0;j<n;++j)i.slots[j]=int16_t(j);assert(net4d3::members(i,i,false));auto stale=i;stale.slots[0]=1;assert(!net4d3::members(stale,i,false));checks+=2;}
 std::printf("NET4E6-GUARDS checks=%u; scalar/provenance models only; no guest writes or native Continue replay\n",checks);
}
