// Actual main-runtime setup with production callbacks and a real test relay.
#include "../experiments/net1/guest.cpp"
extern "C" EMSCRIPTEN_KEEPALIVE int net4e10_main_setup(){
 if(!emscripten_is_main_runtime_thread())return EMSCRIPTEN_RESULT_FAILED;
 EmscriptenWebSocketCreateAttributes attrs{};attrs.url="ws://127.0.0.1:8004/net1";attrs.createOnMainThread=true;
 return net1::socketinit::initialize(net1::websocket,attrs,{net1::openCallback,net1::messageCallback,net1::closeCallback,net1::errorCallback});
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4e10_main_state(){
 static std::string s;std::lock_guard<std::mutex> lock(net1::transport.mutex);
 s="{\"handle\":"+std::to_string(net1::websocket.load())+",\"ready\":"+std::to_string(net1::transport.ready)+",\"dead\":"+std::to_string(net1::transport.dead)+",\"revision\":"+std::to_string(net1::transport.revision)+"}";return s.c_str();
}
int main(){return 0;}
