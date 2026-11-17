#pragma once
// One main-runtime operation: no event-loop turn between create and all handlers.
#include <emscripten/websocket.h>
#include <emscripten/threading.h>
#include <emscripten/proxying.h>
#include <atomic>
#include <cstdio>
namespace net1::socketinit {
struct Callbacks {
 em_websocket_open_callback_func open;
 em_websocket_message_callback_func message;
 em_websocket_close_callback_func close;
 em_websocket_error_callback_func error;
};
struct SDK {
 static bool main(){return emscripten_is_main_runtime_thread();}
 static int create(EmscriptenWebSocketCreateAttributes a){return emscripten_websocket_new(&a);}
 static int message(int s,em_websocket_message_callback_func f){return emscripten_websocket_set_onmessage_callback_on_thread(s,nullptr,f,EM_CALLBACK_THREAD_CONTEXT_MAIN_RUNTIME_THREAD);}
 static int closeHandler(int s,em_websocket_close_callback_func f){return emscripten_websocket_set_onclose_callback_on_thread(s,nullptr,f,EM_CALLBACK_THREAD_CONTEXT_MAIN_RUNTIME_THREAD);}
 static int errorHandler(int s,em_websocket_error_callback_func f){return emscripten_websocket_set_onerror_callback_on_thread(s,nullptr,f,EM_CALLBACK_THREAD_CONTEXT_MAIN_RUNTIME_THREAD);}
 static int open(int s,em_websocket_open_callback_func f){return emscripten_websocket_set_onopen_callback_on_thread(s,nullptr,f,EM_CALLBACK_THREAD_CONTEXT_MAIN_RUNTIME_THREAD);}
 static int close(int s){return emscripten_websocket_close(s,1000,"NET-1 initialization failed");}
 static int remove(int s){return emscripten_websocket_delete(s);}
 static void report(int s,int result,int closeResult,int deleteResult){
  static unsigned reports=0;if(result||reports++<24)std::fprintf(stderr,"[net1-init] atomic-main-runtime handle=%d callbacksInstalled=%d result=%d closeResult=%d deleteResult=%d\n",s,result==0?4:0,result,closeResult,deleteResult);
 }
};
// API double support is confined to guard tests. No event/packet is invoked here.
template<class API=SDK> int configure(std::atomic<int>& published,const EmscriptenWebSocketCreateAttributes& attrs,const Callbacks& cb){
 if(!API::main()||published.load()!=0||!attrs.url||!cb.open||!cb.message||!cb.close||!cb.error)return EMSCRIPTEN_RESULT_INVALID_PARAM;
 const int s=API::create(attrs);if(s<=0){const int result=s?s:EMSCRIPTEN_RESULT_FAILED;API::report(s,result,0,0);return result;}
 int expected=0;
 if(!published.compare_exchange_strong(expected,s)){const int cr=API::close(s),dr=API::remove(s);API::report(s,EMSCRIPTEN_RESULT_FAILED,cr,dr);return EMSCRIPTEN_RESULT_FAILED;}
 int result=API::message(s,cb.message);
 if(result==EMSCRIPTEN_RESULT_SUCCESS)result=API::closeHandler(s,cb.close);
 if(result==EMSCRIPTEN_RESULT_SUCCESS)result=API::errorHandler(s,cb.error);
 if(result==EMSCRIPTEN_RESULT_SUCCESS)result=API::open(s,cb.open);
 if(result!=EMSCRIPTEN_RESULT_SUCCESS){
  expected=s;published.compare_exchange_strong(expected,0);
  const int cr=API::close(s),dr=API::remove(s);API::report(s,result,cr,dr);return result;
 }
 API::report(s,0,0,0);return EMSCRIPTEN_RESULT_SUCCESS;
}
struct Request {std::atomic<int>* published;EmscriptenWebSocketCreateAttributes attrs;Callbacks callbacks;int result=EMSCRIPTEN_RESULT_FAILED;};
inline void run(void* data){auto& r=*static_cast<Request*>(data);r.result=configure(*r.published,r.attrs,r.callbacks);}
inline int initialize(std::atomic<int>& published,const EmscriptenWebSocketCreateAttributes& attrs,const Callbacks& cb){
 Request r{&published,attrs,cb};
 if(emscripten_is_main_runtime_thread())run(&r);
 else if(!emscripten_proxy_sync(emscripten_proxy_get_system_queue(),emscripten_main_runtime_thread_id(),run,&r))return EMSCRIPTEN_RESULT_FAILED;
 return r.result;
}
}
