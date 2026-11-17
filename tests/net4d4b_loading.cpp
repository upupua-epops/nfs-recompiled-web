#include "../experiments/net4d4b/admission.h"
static_assert(net4d4b::caller(0x49bb07,60,15,0,true));
static_assert(net4d4b::caller(0x49bb83,60,16,1,false));
static_assert(!net4d4b::caller(0x49bb07,60,17,2,true));
static_assert(!net4d4b::caller(0x49bb07,60,15,0,false));
static_assert(!net4d4b::caller(0x49bc3b,60,23,0,true));
static_assert(!net4d4b::caller(0x49bb83,30,16,1,false));
#define NFS_NET4D1B_BOOTSTRAP 1
#include <net4d4a_control.h>
