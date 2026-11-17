#include "../experiments/net4d5b/harness_observer.h"
namespace {
[[maybe_unused]] const bool ruleControls=[](){
 for(uint32_t n:{2u,3u,4u,8u})for(const auto& r:net4d5b::rules)for(bool host:{false,true}){
  const bool role=r.role<0||host==bool(r.role);const uint32_t limit=r.indexed?n:1;
  for(uint32_t i=0;i<limit;++i){const auto phase=r.base+(r.indexed?i:0);
   NFS2_ASSERT(net4d5b::arguments(r.site,r.timeout,phase,i,n,host)==role);
   NFS2_ASSERT(!net4d5b::arguments(r.site,r.timeout+1,phase,i,n,host));
   NFS2_ASSERT(!net4d5b::arguments(r.site,r.timeout,phase+1,i,n,host));
  }
  if(r.indexed){NFS2_ASSERT(!net4d5b::arguments(r.site,r.timeout,r.base+n,n,n,host));NFS2_ASSERT(!net4d5b::arguments(r.site,r.timeout,r.base,0xffffffff,n,host));}
 }
 for(uint32_t site:{0x49acb1u,0x49acc0u,0x4c56c7u,0x4c588du,0x4c590cu,0x4c556eu,0x44e4f4u,0x4c7ed7u,0x4c7f77u,0xdeadbeefu})NFS2_ASSERT(!net4d5b::lookup(site));
 NFS2_ASSERT(net4d5b::arguments(0x49acea,30,31,0xffffffff,8,true));return true;
}();
}
#define NFS_NET4D1B_BOOTSTRAP 1
#include <net4d4a_control.h>
