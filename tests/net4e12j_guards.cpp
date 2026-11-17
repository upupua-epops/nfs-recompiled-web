#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e12c/observe.h"
inline void diagnosticChecks(){
 unsigned checks=0;
 // Diagnostic limiter facts only, no native scope, message or admission invoked.
 for(bool initialWait:{false,true}){
  net4e12j::ScopeState s;assert(s.observation(false,initialWait)==0);++checks;
  assert(s.observation(true,initialWait)==1);++checks;
  for(unsigned i=0;i<100;++i){assert(s.observation(true,false)==0);++checks;}
  assert(s.observation(true,true)==(initialWait?0u:2u));++checks;
  for(unsigned i=0;i<100;++i){assert(s.observation(true,true)==0);++checks;}
 }
 std::ostringstream o;o<<net4e12j::Value{}<<','<<net4e12j::Value{true,0}<<','<<net4e12j::Value{true,8};assert(o.str()=="null,0,8");++checks;
 assert(std::string(net4e12c::diagnosticSnapshot()).find("\"records\":[]")!=std::string::npos);++checks;
 assert(net4e12j::staticMapped(0x536000,4));assert(net4e12j::staticMapped(0x56d5fe,2));
 assert(!net4e12j::staticMapped(0x56d600,1));assert(!net4e12j::staticMapped(0x56dfff,2));
 assert(net4e12j::staticMapped(0x56e000,4));assert(net4e12j::staticMapped(0xa1effe,2));
 assert(!net4e12j::staticMapped(0xa1efff,2));assert(net4e12j::staticMapped(0x7a22e8,7*108));
 assert(!net4e12j::staticMapped(0,4));assert(!net4e12j::staticMapped(0xffffffffu,4));checks+=10;
 net4e12j::Reader missing{nullptr};assert(!missing.read(0xffffffffu,4).available&&!missing.read(0,3).available);++checks;
 for(unsigned mask=0;mask<2048;++mask){
  net4d3::Guards g;bool* flags[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};
  for(unsigned j=0;j<11;++j)*flags[j]=bool(mask&(1u<<j));const auto before=net4d3::rejection(g);
  net4e12j::ScopeState observation;observation.observation(before==6,g.contenders);
  assert(net4d3::rejection(g)==before);++checks;
 }
 assert(net4e12j::captureAttempts==0&&net4e12c::used==0&&net4e12j::scopeSequence==0);++checks;
 for(unsigned j=0;j<8;++j)assert(net4e2b::ackPublished8[j]==0&&net4e2b::ackConsumed8[j]==0);
 std::printf("NET4E12J PASS diagnostic checks=%u; limiter/null serialization only; no native Runtime8 rejection reproduced\n",checks);
}


#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e12c/observe.h"
using I=net4e8::retirement::Input;
using U=uint32_t;
// Independent old connection reference for scalar test records, not guest state.
bool oldConnection(const I& i){
 if(i.count<=2||i.count>8||!i.current||i.current>=i.count||i.arenaLive+1!=i.count)return false;
 for(U j=1;j<i.count;++j){const auto& p=i.peers[j];
  if(p.pointer<0x7a22e8||p.pointer-0x7a22e8>=7*108||(p.pointer-0x7a22e8)%108||!p.mapped||!p.status)return false;
  for(U k=1;k<j;++k)if(i.peers[k].pointer==p.pointer)return false;}
 return true;
}
I active(U n,U current){I i;i.count=n;i.current=current;i.arenaLive=n-1;for(U j=1;j<n&&j<8;++j)i.peers[j]={0x7a22e8+108*(j-1),1,0,true};return i;}
bool decision(const I& i,net4d3::Guards g){g.connection=oldConnection(i)||net4e8::retirement::completed(i);return net4d3::rejection(g)==0;}
int main(){
 diagnosticChecks();
 using net4e8::retirement::completed;unsigned checks=0,differences=0;
 for(U n:{2u,3u,4u,8u})for(U site:{0x4c58afu,0x4c588du,0u})for(U t:{20u,30u})for(U phase:{1u,9u})for(bool host:{false,true}){
  assert(net4e8::arguments(site,t,phase,n,host)==(site==0x4c58af&&t==20&&phase==1&&n>2&&host));++checks;
 }
 for(unsigned mask=0;mask<16;++mask){net4e8::ChainFacts f{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};assert(net4e8::complete(f)==(mask==15));++checks;}
 assert(net4e8::nativeOrder(1,1,1)&&!net4e8::nativeOrder(9,1,1)&&!net4e8::nativeOrder(1,0,1)&&!net4e8::nativeOrder(1,1,0));checks+=4;
 const net4d3::Guards all{true,true,true,true,true,true,true,true,true,true,true};
 auto exact=active(3,2);exact.peers[1].status=0;exact.peers[1].gate=1;exact.arenaLive=1;
 assert(!oldConnection(exact)&&completed(exact)&&decision(exact,all));++checks;
 auto noWait=all;noWait.contenders=false;assert(!decision(exact,noWait));++checks;
 auto satisfied=all;satisfied.pending=net4e8::pending(0,1);assert(!decision(exact,satisfied));++checks;
 for(U survivor:{1u,2u}){
  auto i=active(3,survivor);assert(oldConnection(i)&&!completed(i)&&decision(i,all));++checks;
  const U d=survivor==1?2:1;i.peers[d].status=0;i.peers[d].gate=1;i.arenaLive=1;
  assert(completed(i)&&decision(i,all));++checks;
  for(U gate:{0u,2u,3u,0xffffu}){auto bad=i;bad.peers[d].gate=gate;assert(!completed(bad)&&!decision(bad,all));++checks;}
  for(U addr:{0u,0x7a22e9u,0x7a22e8u+7*108,0xfffffff0u}){auto bad=i;bad.peers[survivor].pointer=addr;assert(!completed(bad)&&!decision(bad,all));++checks;}
  auto bad=i;bad.peers[survivor].mapped=false;assert(!decision(bad,all));++checks;
  bad=i;bad.peers[d].mapped=false;assert(!decision(bad,all));++checks;
  bad=i;bad.peers[d].pointer=bad.peers[survivor].pointer;assert(!decision(bad,all));++checks;
  bad=i;bad.peers[survivor].status=0;bad.arenaLive=0;assert(!decision(bad,all));++checks;
  bad=i;bad.peers[survivor].gate=1;assert(!decision(bad,all));++checks;
  bad=i;bad.hostGate=1;assert(!decision(bad,all));++checks;
  bad=i;bad.arenaLive=2;assert(!decision(bad,all));++checks;
  for(unsigned j=0;j<11;++j){auto g=all;bool* guards[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};
   if(j==5)continue;*guards[j]=false;assert(!decision(i,g));++checks;}
 }
 for(U n:{2u,4u,8u})for(U k=1;k<n;++k){auto i=active(n,k);assert(!completed(i));++checks;
  for(U d=1;d<n;++d){auto bad=i;bad.peers[d].status=0;bad.peers[d].gate=1;--bad.arenaLive;assert(!completed(bad));assert((oldConnection(bad)||completed(bad))==oldConnection(bad));checks+=2;}}
 // Exhaustive A/B over scalar native-status/gate combinations. No VM, packet,
 // callback or participant is fabricated; this is not a racing reproduction.
 for(U n:{2u,3u,4u,8u})for(U k=0;k<=n;++k)for(U live=0;live<8;++live)
 for(U h=0;h<3;++h)for(U g1=0;g1<4;++g1)for(U g2=0;g2<4;++g2)
 for(U l1=0;l1<2;++l1)for(U l2=0;l2<2;++l2){
  auto i=active(n,k);i.hostGate=h;i.arenaLive=live;i.peers[1].gate=g1;i.peers[1].status=l1;i.peers[2].gate=g2;i.peers[2].status=l2;
  const bool a=oldConnection(i),e=completed(i),b=a||e;assert(!a||b);
  if(a!=b){++differences;assert(n==3&&h==0&&(k==1||k==2)&&live==1);const U d=k==1?2:1;assert(i.peers[k].gate==0&&i.peers[k].status&&i.peers[d].gate==1&&!i.peers[d].status);}
  if(n!=3||!e)assert(a==b);++checks;
 }
 assert(differences>0);assert(!net4e8::handoffs&&net4e8::rejected[6]==0);
 for(U j=0;j<8;++j)assert(net4e4::ackPublished9[j]==0&&net4e4::ackConsumed9[j]==0);
 std::printf("NET4E12G-GUARDS PASS checks=%u; newly-permitted scalar cases=%u; exact N3 exception only; no native departure/ACK/handoff execution\n",checks,differences);
}
