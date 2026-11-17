#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e12c/observe.h"
using U=uint32_t;
using RI=net4e2b::retirement::Input;

// Independent old connection reference for scalar test records, not guest state.
bool runtimeOld(const RI& i){
 if(i.count<=2||i.count>8||!i.current||i.current>=i.count||i.arenaLive+1!=i.count)return false;
 for(U j=1;j<i.count;++j){const auto& p=i.peers[j];
  if(p.pointer<0x7a22e8||p.pointer-0x7a22e8>=7*108||(p.pointer-0x7a22e8)%108||!p.mapped||!p.status)return false;
  for(U k=1;k<j;++k)if(i.peers[k].pointer==p.pointer)return false;}
 return true;
}
RI runtimeActive(U n,U current){RI i;i.count=n;i.current=current;i.arenaLive=n-1;for(U j=1;j<n&&j<8;++j)i.peers[j]={0x7a22e8+108*(j-1),1,0,true};return i;}
bool runtimeDecision(const RI& i,net4d3::Guards g){g.connection=runtimeOld(i)||net4e2b::retirement::completed(i);return net4d3::rejection(g)==0;}
int runtimeChecks(){
 using net4e2b::retirement::completed;unsigned checks=0,differences=0;
 for(U n:{2u,3u,4u,8u})for(U site:{0x4c56c7u,0x4c58afu,0u})for(U t:{20u,30u})for(U phase:{1u,8u,9u})for(U target:{0u,690u}){
  assert(net4e2b::arguments(site,t,phase,target,n)==(site==0x4c56c7&&t==30&&phase==8&&target&&n>2));++checks;
 }
 assert(net4e2b::rolePc(true,0x4a6ab0)&&!net4e2b::rolePc(true,0x4a6b87));checks+=2;
 for(unsigned mask=0;mask<256;++mask){net4e2b::Order o{8,690,690,1,690,690,1,690};
  if(mask&1)o.phase=1;if(mask&2)o.target=0;if(mask&4)o.savedTarget=689;if(mask&8)o.pending=0;
  if(mask&16)o.publishedTarget=689;if(mask&32)o.previousTarget=689;if(mask&64)o.disabled=0;if(mask&128)o.consumed=689;
  assert(net4e2b::nativeOrder(o)==(mask==0));++checks;
 }
 const net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};
 auto exact=runtimeActive(3,2);exact.peers[1].status=0;exact.peers[1].gate=1;exact.arenaLive=1;
 assert(!runtimeOld(exact)&&completed(exact)&&runtimeDecision(exact,all));++checks;
 auto noWait=all;noWait.contenders=false;assert(!runtimeDecision(exact,noWait));++checks;
 auto satisfied=all;satisfied.pending=net4e2b::pending(true,0,8,0);assert(!runtimeDecision(exact,satisfied));++checks;
 for(U ack:{0u,1u,7u,8u,9u,0xffffu}){
  auto g=all;g.pending=net4e2b::pending(true,0,ack,0);
  assert(runtimeDecision(exact,g)==(ack!=8));++checks;
 }
 for(unsigned mask=0;mask<2048;++mask){
  net4d3::Guards g;bool* flags[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};
  for(unsigned j=0;j<11;++j)*flags[j]=bool(mask&(1u<<j));
  assert(runtimeDecision(exact,g)==((mask|32u)==2047u));++checks;
 }
 for(U survivor:{1u,2u}){
  auto i=runtimeActive(3,survivor);assert(runtimeOld(i)&&!completed(i)&&runtimeDecision(i,all));++checks;
  const U d=survivor==1?2:1;i.peers[d].status=0;i.peers[d].gate=1;i.arenaLive=1;
  assert(completed(i)&&runtimeDecision(i,all));++checks;
  for(U gate:{0u,2u,3u,0xffffu}){auto bad=i;bad.peers[d].gate=gate;assert(!completed(bad)&&!runtimeDecision(bad,all));++checks;}
  for(U addr:{0u,0x7a22e9u,0x7a22e8u+7*108,0xfffffff0u}){auto bad=i;bad.peers[survivor].pointer=addr;assert(!completed(bad)&&!runtimeDecision(bad,all));++checks;}
  auto bad=i;bad.peers[survivor].mapped=false;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.peers[d].mapped=false;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.peers[d].pointer=bad.peers[survivor].pointer;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.peers[survivor].status=0;bad.arenaLive=0;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.peers[survivor].gate=1;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.hostGate=1;assert(!runtimeDecision(bad,all));++checks;
  bad=i;bad.arenaLive=2;assert(!runtimeDecision(bad,all));++checks;
  for(unsigned j=0;j<11;++j){auto g=all;bool* guards[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};
   if(j==5)continue;*guards[j]=false;assert(!runtimeDecision(i,g));++checks;}
 }
 for(U n:{2u,4u,8u})for(U k=1;k<n;++k){auto i=runtimeActive(n,k);assert(!completed(i));++checks;
  for(U d=1;d<n;++d){auto bad=i;bad.peers[d].status=0;bad.peers[d].gate=1;--bad.arenaLive;assert(!completed(bad));assert((runtimeOld(bad)||completed(bad))==runtimeOld(bad));checks+=2;}}
 // Exhaustive A/B over scalar native-status/gate combinations. No VM, packet,
 // callback or participant is fabricated; this is not a racing reproduction.
 for(U n:{2u,3u,4u,8u})for(U k=0;k<=n;++k)for(U live=0;live<8;++live)
 for(U h=0;h<3;++h)for(U g1=0;g1<4;++g1)for(U g2=0;g2<4;++g2)
 for(U l1=0;l1<2;++l1)for(U l2=0;l2<2;++l2){
  auto i=runtimeActive(n,k);i.hostGate=h;i.arenaLive=live;i.peers[1].gate=g1;i.peers[1].status=l1;i.peers[2].gate=g2;i.peers[2].status=l2;
  const bool a=runtimeOld(i),e=completed(i),b=a||e;assert(!a||b);
  if(a!=b){++differences;assert(n==3&&h==0&&(k==1||k==2)&&live==1);const U d=k==1?2:1;assert(i.peers[k].gate==0&&i.peers[k].status&&i.peers[d].gate==1&&!i.peers[d].status);}
  if(n!=3||!e)assert(a==b);++checks;
 }
 assert(differences>0);assert(!net4e2b::grants&&net4e2b::denials[6]==0);
 assert(!net4e2b::callbacks8&&!net4e2b::requests8&&!net4e2b::replyCalls8);
 for(U j=0;j<8;++j)assert(net4e2b::ackPublished8[j]==0&&net4e2b::ackConsumed8[j]==0);
 for(U j=0;j<8;++j)assert(net4e4::ackPublished9[j]==0&&net4e4::ackConsumed9[j]==0);
 std::printf("NET4E12L-GUARDS PASS checks=%u; newly-permitted scalar cases=%u; exact N3 exception only; no native departure/ACK/handoff execution\n",checks,differences);
 return 0;
}

int main(){return runtimeChecks();}
