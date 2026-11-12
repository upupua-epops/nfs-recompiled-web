#include "../experiments/net1/role_selection.h"
#include <cassert>
#include <cstdio>
int main(){
 using net1::RoleSelection;RoleSelection s;
 assert(s.begin(1)&&s.pending&&s.confirmed==0);
 auto token=s.serial;assert(!s.begin(2));assert(!s.acknowledge(token+1,1,0));assert(!s.acknowledge(token,2,0));
 assert(s.acknowledge(token,1,0)&&s.confirmed==1&&!s.pending);
 assert(s.begin(0)&&s.confirmed==1);assert(s.acknowledge(s.serial,0,0)&&s.confirmed==0);
 assert(s.begin(2));assert(s.acknowledge(s.serial,2,10048)&&s.error==10048&&s.confirmed==0);
 assert(s.begin(2));assert(s.acknowledge(s.serial,2,0)&&s.confirmed==2&&s.error==0);
 s.disconnected();assert(s.confirmed==0&&!s.pending&&s.error==10054);
 assert(!s.begin(3));
 std::puts("NET3-ROLE-STATE-PASS: neutral, confirmed roles, release/retry, invalid/duplicate/stale responses and disconnection; no native UI claim");
}
