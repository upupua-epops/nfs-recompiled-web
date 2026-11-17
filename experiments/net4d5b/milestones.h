#pragma once
// Passive, bounded native milestones. These do not participate in admission.
#include "admission.h"
namespace net4d5b {
struct Milestone { U pc; const char* category; const char* name; };
inline constexpr Milestone milestones[]={
 {0x49bab0,"resources","car-loading-entry"},
 {0x49bb8b,"resources","redistribution-loop-entry"},
 {0x49bc70,"resources","resource-loops-returned"},
 {0x49b800,"transfer","car-metadata-send"},
 {0x49b9b0,"transfer","car-chunks-send"},
 {0x49b540,"resources","car-resource-open"},
 {0x49b5f0,"transfer","car-chunks-consume"},
 {0x49acd0,"resources","resource-completion-entry"},
 {0x49acef,"resources","completion31-returned"},
 {0x4a3690,"world-initialization","original-world-entry"},
 {0x474ca0,"scene-initialization","scene-entry"},
 {0x474cb3,"scene-initialization","scene13-returned"},
 {0x4c5e80,"configuration-transfer","configuration-entry"},
 {0x4c6080,"configuration-transfer","configuration-chunk-callback"},
 {0x4c5fa3,"configuration-transfer","configuration4-returned"},
 {0x4c63c0,"input-initialization","input-prerequisites"},
 {0x4c63f0,"input-initialization","input-ring-setup"},
 {0x4c64d3,"input-initialization","input6-returned"},
 {0x4c4e40,"world-input","world-input-gate"},
 {0x4c48d0,"world-update","native-world-step"}
};
inline std::array<uint64_t,20> milestoneTokens{}; // Only accessed with this application's VM held.
inline uint64_t firstMilestoneToken=0;
inline std::deque<std::string> dependencyHistory;
inline std::atomic<uint64_t> dependencyDrops{0};
inline void milestone(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!enabled||!net4d3::bound||net4d3::boundApp!=a||!a->executionContextHeld(c))return;
 U id=0;for(;id<20;++id)if(milestones[id].pc==pc)break;if(id==20)return;
 const uint64_t token=completionSerial.load()+1;if(milestoneTokens[id]==token)return;
 std::unique_lock<std::mutex> lock(publication,std::try_to_lock);
 if(!lock.owns_lock()){++dependencyDrops;return;}
 milestoneTokens[id]=token;const bool first=firstMilestoneToken!=token;firstMilestoneToken=token;
 std::ostringstream o;o.precision(15);o<<"{\"ms\":"<<emscripten_get_now()<<",\"pc\":"<<pc
  <<",\"category\":\""<<milestones[id].category<<"\",\"milestone\":\""<<milestones[id].name
  <<"\",\"afterCompletionSerial\":"<<token-1<<",\"lastCompleted\":"<<lastCompleted
  <<",\"firstObservedAfterCompletion\":"<<(first?"true":"false")
  <<",\"nativeClock128Hz\":"<<U(a->getMemory<U>(0x79c1a4))
  <<",\"configurationCursor\":"<<U(a->getMemory<U>(0x7d36d0))
  <<",\"mode6fd3a0\":"<<U(a->getMemory<U>(0x6fd3a0))
  <<",\"worldEntry7d3698\":"<<U(a->getMemory<U>(0x7d3698))<<'}';
 if(dependencyHistory.size()==64)dependencyHistory.pop_front();dependencyHistory.push_back(o.str());
}
inline const char* diagnosticSnapshot(){
 static std::string result;result=combinedSnapshot();if(result.empty()||result.back()!='}')return result.c_str();
 result.pop_back();result+=",\"nativeDependencies\":{\"scope\":\"first selected milestones per barrier completion; not proof of a blocking cause\",\"drops\":"+std::to_string(dependencyDrops.load());
 std::unique_lock<std::mutex> lock(publication,std::try_to_lock);
 if(!lock.owns_lock())result+=",\"busy\":true}}";
 else {result+=",\"recent\":[";bool first=true;for(const auto& e:dependencyHistory){if(!first)result+=',';first=false;result+=e;}result+="]}}";}
 return result.c_str();
}
}
