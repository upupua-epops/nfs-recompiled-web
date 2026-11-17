#include "../experiments/net4d3/admission.h"
namespace {
// Pure CPU-copy controls, not guest state or synthetic EA callbacks.
[[maybe_unused]] const bool cancellationComparison=[](){
 x86::CPU before{};auto after=before;after.terminate=true;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(before,after));
 after.eax^=1;NFS2_ASSERT(!net4d3::sameArchitecturalCPU(before,after));
 return true;
}();
}
#define NFS_NET4D1B_BOOTSTRAP 1
#include "net4d1_start.cpp"
