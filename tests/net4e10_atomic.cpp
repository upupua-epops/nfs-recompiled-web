#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../experiments/net1/websocket_init.h"
#include <cassert>
#include <vector>
// Failure doubles exercise setup only: they never invoke callbacks or emit packets.
using namespace net1::socketinit;
static bool op(int,const EmscriptenWebSocketOpenEvent*,void*){assert(false);return false;}
static bool msg(int,const EmscriptenWebSocketMessageEvent*,void*){assert(false);return false;}
static bool cl(int,const EmscriptenWebSocketCloseEvent*,void*){assert(false);return false;}
static bool er(int,const EmscriptenWebSocketErrorEvent*,void*){assert(false);return false;}
struct Double {
 inline static std::atomic<int>* handle=nullptr;inline static int failure=0,created=7;inline static bool onMain=true,changeDuringCreate=false;
 inline static std::vector<int> calls;
 static bool main(){return onMain;}
 static int create(const EmscriptenWebSocketCreateAttributes&){calls.push_back(1);if(changeDuringCreate)*handle=9;return created;}
 static int step(int n,int s){assert(s==7&&handle->load()==7);calls.push_back(n);return failure==n?-3:0;}
 static int message(int s,em_websocket_message_callback_func f){assert(f==msg);return step(2,s);}
 static int closeHandler(int s,em_websocket_close_callback_func f){assert(f==cl);return step(3,s);}
 static int errorHandler(int s,em_websocket_error_callback_func f){assert(f==er);return step(4,s);}
 static int open(int s,em_websocket_open_callback_func f){assert(f==op);return step(5,s);}
 static int close(int s){assert(s==7&&(handle->load()==0||handle->load()==9));calls.push_back(6);return -6;}
 static int remove(int s){assert(s==7&&(handle->load()==0||handle->load()==9));calls.push_back(7);return 0;}
 static void report(int,int,int,int){}
};
int main(){
 std::atomic<int> handle{0};Double::handle=&handle;Callbacks cb{op,msg,cl,er};EmscriptenWebSocketCreateAttributes attrs{};attrs.url="guard-only-not-a-server";
 assert(configure<Double>(handle,attrs,cb)==0&&handle==7);assert((Double::calls==std::vector<int>{1,2,3,4,5}));
 for(int fail=2;fail<=5;++fail){handle=0;Double::calls.clear();Double::failure=fail;assert(configure<Double>(handle,attrs,cb)==-3&&handle==0);assert(Double::calls.size()==unsigned(fail+2)&&Double::calls[fail]==6&&Double::calls.back()==7);}
 Double::failure=0;for(int bad:{0,-1,-3}){handle=0;Double::created=bad;Double::calls.clear();assert(configure<Double>(handle,attrs,cb)<0&&handle==0);assert(Double::calls==std::vector<int>{1});}
 Double::created=7;Double::calls.clear();handle=9;assert(configure<Double>(handle,attrs,cb)<0&&handle==9&&Double::calls.empty());handle=0;Double::onMain=false;assert(configure<Double>(handle,attrs,cb)<0&&handle==0&&Double::calls.empty());Double::onMain=true;
 for(unsigned i=0;i<4;++i){auto absent=cb;switch(i){case 0:absent.open=nullptr;break;case 1:absent.message=nullptr;break;case 2:absent.close=nullptr;break;case 3:absent.error=nullptr;}assert(configure<Double>(handle,attrs,absent)<0&&handle==0&&Double::calls.empty());}
 Double::calls.clear();Double::changeDuringCreate=true;assert(configure<Double>(handle,attrs,cb)<0&&handle==9);assert((Double::calls==std::vector<int>{1,6,7}));Double::changeDuringCreate=false;handle=0;
 // A second successful lifecycle is a new actual setup, not a retry in configure.
 Double::calls.clear();assert(configure<Double>(handle,attrs,cb)==0&&handle==7);assert((Double::calls==std::vector<int>{1,2,3,4,5}));
 std::puts("NET4E10-ATOMIC-GUARDS-PASS: handle-before-callbacks, exact pointers/order, error cleanup, no callbacks/packets emitted; SDK failure doubles only");
}
