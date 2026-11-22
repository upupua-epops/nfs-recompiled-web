#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../experiments/net4s2/observe.h"
using U=uint32_t;
int main(){unsigned checks=0;using Op=net4s2::Operation;
 for(U caller:{0u,0x44e4c0u,0x4c5720u})for(U site:{0u,0x44e4f4u,0x4415d1u,0x4c590cu,0x4c594cu,0x4c5991u})
 for(U timeout:{0u,20u,30u,40u})for(U phase:{1u,7u,11u,32u,33u})for(U n:{0u,1u,2u,3u,4u,5u,6u,7u,8u,9u})for(bool host:{false,true})for(U action:{0u,2u,3u,4u,5u}){
  const Op expected=host&&n>=3&&n<=8&&caller==0x44e4c0&&site==0x44e4f4&&timeout==40&&phase==33?Op::Summary33:
   host&&n>=3&&n<=8&&caller==0x4c5720&&site==0x4c590c&&timeout==20&&phase==32&&action==4?Op::EarlyQuit32:Op::None;
  assert(net4s2::arguments(caller,site,timeout,phase,n,host,action)==expected);++checks;
 }
 for(bool host:{false,true})for(U local:{0u,1u,2u,7u})for(U pc:{0u,0x4a6ab0u,0x4a6b87u,0x4a6c38u}){
  assert(net4s2::rolePc(host,local,pc)==(host&&local==0&&pc==0x4a6ab0));++checks;}
 for(Op op:{Op::None,Op::Summary33,Op::EarlyQuit32})for(U provider:{0u,1u,2u})for(U phase:{0u,2u,3u})for(U topology:{0u,1u,2u})
 for(U cancel:{0u,1u})for(U mode:{0u,1u,2u,0x7fffffffu,0x80000000u,0xffffffffu})for(U input:{0u,1u,2u,0xffffffffu}){
  const bool expected=provider==2&&phase==3&&topology==1&&!cancel&&
   ((op==Op::Summary33&&mode>=2&&mode<=0x7fffffffu)||(op==Op::EarlyQuit32&&mode>1&&int32_t(input)<=1));
  assert(net4s2::session(op,provider,phase,topology,cancel,mode,input)==expected);++checks;
 }
 net4s2::Connections good;good.count=3;good.current=1;good.live=2;good.peers[1]={0x7a22e8,1,0,true};good.peers[2]={0x7a2354,1,0,true};
 assert(net4s2::connections(good));++checks;
 for(U j:{1u,2u}){
  auto in=good;in.current=j;assert(net4s2::connections(in));++checks;
  for(U pointer:{0u,0x7a22e9u,0x7a25dcu,0xfffffff0u}){auto b=in;b.peers[j].pointer=pointer;assert(!net4s2::connections(b));++checks;}
  auto b=in;b.peers[j].mapped=false;assert(!net4s2::connections(b));++checks;
  b=in;b.peers[j].status=0;assert(!net4s2::connections(b));++checks;
  for(U gate:{1u,2u}){b=in;b.peers[j].gate=gate;assert(!net4s2::connections(b));++checks;}
 }
 for(U n:{0u,2u,4u,8u,9u}){auto b=good;b.count=n;assert(!net4s2::connections(b));++checks;}
 for(U live:{0u,1u,3u,7u}){auto b=good;b.live=live;assert(!net4s2::connections(b));++checks;}
 for(U peer:{0u,3u,7u}){auto b=good;b.current=peer;assert(!net4s2::connections(b));++checks;}
 auto duplicate=good;duplicate.peers[2].pointer=duplicate.peers[1].pointer;assert(!net4s2::connections(duplicate));++checks;
 auto gated=good;gated.hostGate=1;assert(!net4s2::connections(gated));++checks;
 for(U n=3;n<=8;++n){
  net4s2::Connections arena;arena.count=n;arena.live=n-1;arena.current=n-1;
  net4d3::Identity identity;identity.count=n;identity.slots.fill(-1);
  for(U j=0;j<n;++j)identity.slots[j]=static_cast<int16_t>(j);
  for(U j=1;j<n;++j){
   identity.peers[j]=0x7a22e8+108*(j-1);
   arena.peers[j]={identity.peers[j],1,0,true};
  }
  assert(net4s2::connections(arena)&&net4d3::members(identity,identity,true));++checks;
  for(U j=1;j<n;++j){
   auto inactive=arena;inactive.peers[j].status=0;--inactive.live;
   auto unmapped=arena;unmapped.peers[j].mapped=false;
   auto retiring=arena;retiring.peers[j].gate=2;
   auto aliased=arena;aliased.peers[j].pointer=arena.peers[j==1?2:1].pointer;
   assert(!net4s2::connections(inactive)&&!net4s2::connections(unmapped)&&
          !net4s2::connections(retiring)&&!net4s2::connections(aliased));++checks;
   auto changed=identity;std::swap(changed.slots[0],changed.slots[j]);
   assert(net4d3::members(changed,changed,true)&&!net4d3::members(changed,identity,true));++checks;
   changed=identity;changed.peers[j]+=108;
   assert(!net4d3::members(changed,identity,true));++checks;
  }
 }
 for(U phase:{32u,33u})for(U ack:{0u,1u,7u,32u,33u})for(U gate:{0u,1u,2u}){
  assert(net4s2::pending(gate,ack,phase)==(gate==0&&ack!=phase));++checks;
 }
 net4d3::Identity id;id.count=3;id.local=0;id.slots={0,1,2,-1,-1,-1,-1,-1};id.peers[1]=good.peers[1].pointer;id.peers[2]=good.peers[2].pointer;
 assert(net4d3::members(id,id,true));++checks;
 auto b=id;b.slots[2]=1;assert(!net4d3::members(b,id,true));++checks;
 b=id;std::swap(b.peers[1],b.peers[2]);assert(!net4d3::members(b,id,true));++checks;
 b=id;b.count=2;assert(!net4d3::members(b,id,true));++checks;
 b=id;b.local=1;assert(!net4d3::members(b,id,true));++checks;
 for(unsigned mask=0;mask<2048;++mask){net4d3::Guards g;bool* flags[]={&g.context,&g.caller,&g.role,&g.session,&g.membership,&g.connection,&g.order,&g.pending,&g.owner,&g.depth,&g.contenders};
  for(U j=0;j<11;++j)*flags[j]=bool(mask&(1u<<j));assert((net4d3::rejection(g)==0)==(mask==2047));++checks;
 }
 // The extracted handoff uses the original CPU comparison. A termination
 // request can survive readmission, but cannot hide a register change.
 x86::CPU before{};
 auto after=before;after.terminate=true;
 assert(net4d3::sameArchitecturalCPU(before,after)&&after.terminate);++checks;
 after.eax=1;
 assert(!net4d3::sameArchitecturalCPU(before,after));++checks;
 for(U i=1;i<3;++i)assert(net4s2::stats[i].calls==0&&net4s2::stats[i].handoffs==0);
 std::printf("NET4S2-GUARDS PASS %u checks; two exact HOST tuples, all-active only\n",checks);
}
