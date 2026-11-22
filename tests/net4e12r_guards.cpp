#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4e12r/observe.h"
using U=uint32_t;
int main(){unsigned checks=0;
 for(U n=0;n<=9;++n)for(U site:{0u,0x4c556eu,0x4c594cu,0x4c54eeu,0x4c590cu})for(U timeout:{0u,20u,30u,120u})for(U phase:{1u,7u,8u,10u,11u,32u}){assert(net4e12r::arguments(site,timeout,phase,n)==(site==0x4c556e&&timeout==120&&phase==7&&n>=3&&n<=8));++checks;}
 for(U n=3;n<=8;++n)for(bool host:{false,true})for(U local=0;local<=8;++local)for(U pc:{0u,0x4a6ab0u,0x4a6b87u,0x4a6c38u}){assert(net4e12r::rolePc(host,local,pc,n)==(host?(local==0&&pc==0x4a6ab0):(local>0&&local<n&&pc==0x4a6b87)));++checks;}
 net4e12r::Connections good;good.count=3;good.current=1;good.live=2;good.peers[1]={0x7a22e8,1,0,true};good.peers[2]={0x7a2354,1,0,true};assert(net4e12r::hostConnections(good));++checks;
 for(U j:{1u,2u}){auto i=good;i.current=j;assert(net4e12r::hostConnections(i));++checks;
  for(U address:{0u,0x7a22e9u,0x7a25dcu,0xfffffff0u}){auto b=i;b.peers[j].pointer=address;assert(!net4e12r::hostConnections(b));++checks;}
  auto b=i;b.peers[j].mapped=false;assert(!net4e12r::hostConnections(b));++checks;
  b=i;b.peers[j].status=0;assert(!net4e12r::hostConnections(b));++checks;
  b=i;b.peers[j].gate=1;assert(!net4e12r::hostConnections(b));++checks;
 }
 auto b=good;b.peers[1].pointer=b.peers[2].pointer;assert(!net4e12r::hostConnections(b));++checks;
 b=good;b.hostGate=1;assert(!net4e12r::hostConnections(b));++checks;
 for(U n:{2u,4u,8u}){b=good;b.count=n;assert(!net4e12r::hostConnections(b));++checks;}
 for(U live:{0u,1u,3u,7u}){b=good;b.live=live;assert(!net4e12r::hostConnections(b));++checks;}
 for(U current:{0u,3u,7u}){b=good;b.current=current;assert(!net4e12r::hostConnections(b));++checks;}
 for(U n=3;n<=8;++n){
  net4e12r::FinishConnections in;in.count=n;in.live=n-1;in.arenaMapped=true;
  net4d3::Identity id{};id.count=n;id.slots.fill(-1);
  for(U j=0;j<n;++j){id.slots[j]=j;if(j)in.peers[j]={0x7a22e8+108*(j-1),1,0,true};}
  assert(net4d3::members(id,id,true));++checks;
  for(U k=1;k<n;++k){
   in.current=k;assert(net4e12r::finishHostConnections(in));++checks;
   for(U j=1;j<n;++j){
    auto bad=in;bad.peers[j].gate=1;bad.peers[j].status=0;--bad.live;assert(!net4e12r::finishHostConnections(bad));++checks;
    bad=in;bad.peers[j].gate=2;assert(!net4e12r::finishHostConnections(bad));++checks;
    bad=in;bad.peers[j].mapped=false;assert(!net4e12r::finishHostConnections(bad));++checks;
    bad=in;bad.peers[j].pointer=0x7a22e8+7*108;assert(!net4e12r::finishHostConnections(bad));++checks;
    for(U l=1;l<j;++l){bad=in;bad.peers[j].pointer=in.peers[l].pointer;assert(!net4e12r::finishHostConnections(bad));++checks;}
   }
   auto bad=in;++bad.live;assert(!net4e12r::finishHostConnections(bad));++checks;
   bad=in;bad.arenaMapped=false;assert(!net4e12r::finishHostConnections(bad));++checks;
   bad=in;bad.hostGate=1;assert(!net4e12r::finishHostConnections(bad));++checks;
   bad=in;bad.current=n;assert(!net4e12r::finishHostConnections(bad));++checks;
  }
  std::array<U,8> gates{};assert(net4e12r::clientGates(n,gates));++checks;
  for(U j=0;j<n;++j){gates[j]=1;assert(net4e12r::clientGates(n,gates)==(n==3));gates[j]=0;++checks;}
 }
 for(U k=0;k<4;++k)for(U live=0;live<5;++live)for(U g0:{0u,1u})for(U g1:{0u,1u,2u})for(U g2:{0u,1u,2u})
 for(U live1:{0u,1u})for(U live2:{0u,1u})for(bool mapped1:{false,true})for(bool mapped2:{false,true}){
  auto legacy=good;legacy.current=k;legacy.live=live;legacy.hostGate=g0;
  legacy.peers[1].gate=g1;legacy.peers[2].gate=g2;legacy.peers[1].status=live1;legacy.peers[2].status=live2;
  legacy.peers[1].mapped=mapped1;legacy.peers[2].mapped=mapped2;
  net4e12r::FinishConnections now;now.count=3;now.current=k;now.live=live;now.hostGate=g0;now.arenaMapped=true;
  now.peers[1]=legacy.peers[1];now.peers[2]=legacy.peers[2];
  assert(net4e12r::hostConnections(legacy)==net4e12r::finishHostConnections(now));++checks;
 }
 for(bool host:{false,true})for(U gate:{0u,1u})for(U ack:{0u,1u,7u,8u})for(U request:{0u,1u,7u,11u}){assert(net4e12r::pending(host,gate,ack,request)==(host?(gate==0&&ack!=7):request!=7));++checks;}
 for(unsigned mask=0;mask<2048;++mask){net4d3::Guards g;bool* p[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};for(U j=0;j<11;++j)*p[j]=bool(mask&(1u<<j));assert((net4d3::rejection(g)==0)==(mask==2047));++checks;}
 net4d3::Identity id;id.count=3;id.local=0;id.slots={0,1,2,-1,-1,-1,-1,-1};id.peers[1]=0x7a22e8;id.peers[2]=0x7a2354;
 assert(net4d3::members(id,id,true));++checks;
 auto wrong=id;wrong.slots[2]=1;assert(!net4d3::members(wrong,id,true));++checks;
 wrong=id;std::swap(wrong.peers[1],wrong.peers[2]);assert(!net4d3::members(wrong,id,true));++checks;
 wrong=id;wrong.count=2;assert(!net4d3::members(wrong,id,true));++checks;
 assert(net4e12r::stats.calls==0&&net4e12r::stats.handoffs==0);
 std::printf("NET4G3-GUARDS PASS %u checks; exact Finish7, dynamic roster and N3 A/B\n",checks);
}
