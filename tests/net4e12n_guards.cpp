#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e12n/observe.h"
using U=uint32_t;
int main(){
 unsigned checks=0;
 for(U n=1;n<=9;++n)for(bool host:{false,true})for(U site:{0u,0x4c594cu,0x4c5991u,0x4c58ccu,0x4c58afu})for(U t:{0u,20u,30u})for(U phase:{1u,8u,9u,10u,11u,32u})for(U action:{1u,2u,3u,4u,5u}){
  unsigned expected=host&&n>=3&&n<=8&&t==20?(site==0x4c594c&&phase==11&&action==3?1:site==0x4c58cc&&phase==10&&action==2?2:0):0;
  assert(net4e12n::kind(site,t,phase,n,host,action)==expected);++checks;
 }
 net4e12n::Connections exact;exact.count=3;exact.current=1;exact.live=2;
 exact.peers[1]={0x7a22e8,1,0,true};exact.peers[2]={0x7a2354,1,0,true};
 assert(net4e12n::connections(exact));++checks;
 for(U peer:{1u,2u}){auto i=exact;i.current=peer;assert(net4e12n::connections(i));++checks;
  for(U bad:{0u,0x7a22e9u,0x7a25dcu,0xfffffff0u}){auto b=i;b.peers[peer].pointer=bad;assert(!net4e12n::connections(b));++checks;}
  auto b=i;b.peers[peer].mapped=false;assert(!net4e12n::connections(b));++checks;
  b=i;b.peers[peer].status=0;assert(!net4e12n::connections(b));++checks;
  b=i;b.peers[peer].gate=1;assert(!net4e12n::connections(b));++checks;
 }
 auto b=exact;b.peers[2].pointer=b.peers[1].pointer;assert(!net4e12n::connections(b));++checks;
 for(U n:{0u,1u,2u,9u}){b=exact;b.count=n;assert(!net4e12n::connections(b));++checks;}
 for(U live:{0u,1u,3u,7u}){b=exact;b.live=live;assert(!net4e12n::connections(b));++checks;}
 for(U current:{0u,3u,7u}){b=exact;b.current=current;assert(!net4e12n::connections(b));++checks;}
 b=exact;b.hostGate=1;assert(!net4e12n::connections(b));++checks;
 for(U n=3;n<=8;++n){
  auto all=exact;all.count=n;all.live=n-1;
  for(U j=1;j<n;++j)all.peers[j]={0x7a22e8+108*(n-1-j),1,0,true};
  for(U j=1;j<n;++j){
   all.current=j;assert(net4e12n::connections(all));++checks;
   auto invalid=all;invalid.peers[j].status=0;invalid.peers[j].gate=1;
   assert(!net4e12n::connections(invalid));++checks;
   invalid=all;invalid.peers[j].gate=2;
   assert(!net4e12n::connections(invalid));++checks;
   invalid=all;invalid.peers[j].mapped=false;
   assert(!net4e12n::connections(invalid));++checks;
   for(U k=j+1;k<n;++k){
    invalid=all;invalid.peers[k].pointer=all.peers[j].pointer;
    assert(!net4e12n::connections(invalid));++checks;
   }
  }
  all.current=n;assert(!net4e12n::connections(all));++checks;
 }
 for(U phase:{10u,11u})for(U gate:{0u,1u,2u})for(U ack:{0u,1u,8u,9u,10u,11u,32u}){assert(net4e12n::pending(gate,ack,phase)==(gate==0&&ack!=phase));++checks;}
 // Every conjunction guard must remain required, including actual contenders.
 for(unsigned mask=0;mask<2048;++mask){net4d3::Guards g;bool* p[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};for(unsigned j=0;j<11;++j)*p[j]=bool(mask&(1u<<j));assert((net4d3::rejection(g)==0)==(mask==2047));++checks;}
 for(auto& s:net4e12n::stats){assert(s.calls==0&&s.handoffs==0);for(auto& a:s.published)assert(a==0);}
 std::printf("NET4E12N-GUARDS PASS %u scalar checks; no synthetic guest/ACK state; exact HOST all-active CS menu contexts only\n",checks);
}
