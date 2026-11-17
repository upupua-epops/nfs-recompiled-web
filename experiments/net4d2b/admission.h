#pragma once
// Harness-only CLIENT extension. The NET-4D2 HOST policy is included unchanged.
#include "../net4d2/admission.h"
namespace net4d2b {
using U = uint32_t;
enum class Deny { None, Disabled, Context, Caller, Role, Session, Membership,
                  Connection, Order, Pending, Owner, Depth, Contenders, Count };
inline constexpr const char* reasons[] = {
    "eligible", "disabled", "context/reentry", "caller/arguments", "role/PC",
    "session/cancel", "membership", "HOST connection", "native ordering",
    "request already satisfied", "VM owner", "recursive-depth", "no-contenders"};
struct Identity {
    U count=0, local=0, hostLive=0;
    std::array<int16_t,8> slots{};
    bool operator==(const Identity& b) const {
        return count==b.count && local==b.local && hostLive==b.hostLive && slots==b.slots;
    }
};
inline bool membership(const Identity& i, const Identity& initial) {
    if (!(i==initial) || i.count<2 || i.count>8 || !i.local || i.local>=i.count) return false;
    std::array<unsigned,8> seen{};
    for (auto slot:i.slots) {
        if (slot<0) continue;
        if (U(slot)>=i.count) return false;
        ++seen[slot];
    }
    for (U machine=0; machine<i.count; ++machine) if (seen[machine]!=1) return false;
    return true;
}
inline Identity identity(win32::WinApplication* a) {
    Identity i;
    i.count=uint16_t(a->getMemory<uint16_t>(0x7a2276));
    i.local=uint16_t(a->getMemory<uint16_t>(0x7a2278));
    i.hostLive=a->getMemory<U>(0x7a230c);
    for (U slot=0;slot<8;++slot) i.slots[slot]=int16_t(a->getMemory<uint16_t>(0x7a227a+2*slot));
    return i;
}
struct Facts {
    bool enabled=false, context=false, client=false, session=false, members=false;
    bool connection=false, order=false, pending=false, owner=false;
    U site=0, timeout=0, phase=0, pc=0, entry=0, depth=0, waiting=0;
};
struct Order {
    // Callback entry, native publication, consumption, response call, return.
    std::array<U,5> first{}, second{};
};
inline bool pendingOrder(const Order& o) {
    for (auto count:o.first) if (count!=1) return false;
    if (o.second[0]>1) return false;
    for (U i=1;i<o.second.size();++i) if (o.second[i]!=0) return false;
    return true;
}
inline Deny eligibility(const Facts& f) {
    if (!f.enabled) return Deny::Disabled;
    if (!f.context) return Deny::Context;
    if (f.site!=0x49acc0 || f.timeout!=30 || f.phase!=1) return Deny::Caller;
    if (!f.client || f.pc!=0x4a6b87) return Deny::Role;
    if (!f.session) return Deny::Session;
    if (!f.members) return Deny::Membership;
    if (!f.connection) return Deny::Connection;
    if (!f.order) return Deny::Order;
    if (!f.pending) return Deny::Pending;
    if (!f.owner || f.entry!=0x600000) return Deny::Owner;
    if (f.depth!=1) return Deny::Depth;
    if (!f.waiting) return Deny::Contenders;
    return Deny::None;
}
inline std::atomic<bool> enabled{false};
inline std::atomic<uint64_t> grants{0}, negatives{0}, realNegatives{0};
inline std::atomic<unsigned> orderingChecks{0};
inline std::array<std::atomic<uint64_t>,size_t(Deny::Count)> rejections{};
inline std::array<std::atomic<unsigned>,2> callbacks{}, requests{}, consumed{}, replies{}, returns{};
inline std::atomic<unsigned> callbackOrdinal{0};
inline std::mutex historyMutex;
inline std::deque<std::string> history;
inline thread_local bool handingOff=false;
inline void event(const char* kind, U leg, U value) {
    std::unique_lock<std::mutex> lock(historyMutex,std::try_to_lock);
    if (!lock.owns_lock()) return;
    std::ostringstream out;
    out<<"{\"kind\":\""<<kind<<"\",\"leg\":"<<leg<<",\"value\":"<<value<<'}';
    if (history.size()==64) history.pop_front();
    history.push_back(out.str());
}
class CallScope;
inline thread_local CallScope* current=nullptr;
class CallScope {
public:
    net4d2::CallScope host;
    CallScope* previous;
    win32::WinApplication* app;
    const x86::CPU* cpu;
    U fs, frame, site, timeout, phase;
    SDL_ThreadID owner;
    Identity initial;
    unsigned reports=0;
    CallScope(win32::WinApplication* a,const x86::CPU& c,U s)
        :host(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),
         frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),owner(SDL_GetCurrentThreadID()) {
        current=this;
        if (a->executionContextHeld(c)) initial=identity(a);
    }
    ~CallScope() { NFS2_ASSERT(current==this); current=previous; }
    CallScope(const CallScope&)=delete;
    CallScope& operator=(const CallScope&)=delete;
};
inline Facts facts(win32::WinApplication* a,const x86::CPU& c,U pc) {
    Facts f; f.enabled=enabled.load(); f.pc=pc;
    const auto* s=current;
    if (!s) return f;
    f.site=s->site; f.timeout=s->timeout; f.phase=s->phase;
    f.context=!handingOff && !s->previous && s->app==a && s->cpu==&c &&
        s->fs==c.efs && s->frame==c.ebp && s->owner==SDL_GetCurrentThreadID() &&
        net4d2::current==&s->host && !net4d2::handingOff && !c.terminate;
    if (!a->executionContextHeld(c)) return f;
    f.client=uint16_t(a->getMemory<uint16_t>(0x7a22da))==0;
    f.session=U(a->getMemory<U>(0x55e71c))==2 && U(a->getMemory<U>(0x7a22e0))==3 &&
        U(a->getMemory<U>(0x7a22e4))==1 && uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
    const auto i=identity(a);
    f.members=membership(i,s->initial);
    f.connection=win32::MemMap::containsRange(0x7a22e8,108) && i.hostLive!=0 && i.hostLive==s->initial.hostLive;
    // These are read-only witnesses of actual original first-leg execution.
    // No test flag is published to guest memory or used to synthesize a reply.
    // The second callback may have started and released VM while acquiring
    // its native critical section. It must still be admitted until publication.
    f.order=pendingOrder({{callbacks[0],requests[0],consumed[0],replies[0],returns[0]},
                          {callbacks[1],requests[1],consumed[1],replies[1],returns[1]}});
    if (c.ebp>=8 && win32::MemMap::containsRange(c.ebp-8,28))
        f.pending=U(a->getMemory<U>(c.ebp-4))==s->phase && uint16_t(a->getMemory<uint16_t>(0x7a229c))!=s->phase;
    win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);
    win32::Mutex::AdmissionSnapshot meta;
    if (vm->tryAdmissionSnapshot(meta)) {
        f.owner=meta.ownerHost==SDL_GetCurrentThreadID(); f.entry=meta.ownerEntry;
        f.depth=meta.depth; f.waiting=meta.waiting;
    }
    return f;
}
inline void checkNegativeFacts(const Facts& valid, const Identity& initial) {
    const auto reject=[](const Facts& f) { NFS2_ASSERT(eligibility(f)!=Deny::None); ++negatives; };
    Facts f=valid; f.enabled=false; reject(f);
    f=valid; f.context=false; reject(f);
    f=valid; f.site=0x49acb1; reject(f);
    f=valid; f.timeout=60; reject(f);
    f=valid; f.phase=8; reject(f);
    f=valid; f.client=false; reject(f);
    f=valid; f.pc=0x4a6ab0; reject(f);
    f=valid; f.session=false; reject(f);
    f=valid; f.members=false; reject(f);
    f=valid; f.connection=false; reject(f);
    f=valid; f.order=false; reject(f);
    f=valid; f.pending=false; reject(f);
    f=valid; f.owner=false; reject(f);
    f=valid; f.entry=0x4df730; reject(f);
    f=valid; f.depth=2; reject(f);
    f=valid; f.depth=0; reject(f);
    f=valid; f.waiting=0; reject(f);
    auto i=initial; i.local=0; NFS2_ASSERT(!membership(i,i)); ++negatives;
    i=initial; i.local=i.count; NFS2_ASSERT(!membership(i,i)); ++negatives;
    i=initial; i.slots.fill(-1); NFS2_ASSERT(!membership(i,i)); ++negatives;
    i=initial; i.slots[1]=i.slots[0]; NFS2_ASSERT(!membership(i,i)); ++negatives;
    i=initial; ++i.hostLive; NFS2_ASSERT(!membership(i,initial)); ++negatives;
    const Order validOrder{{1,1,1,1,1},{0,0,0,0,0}};
    NFS2_ASSERT(pendingOrder(validOrder)); ++orderingChecks;
    auto order=validOrder; order.second[0]=1;
    NFS2_ASSERT(pendingOrder(order)); ++orderingChecks;
    for (U field=0;field<5;++field) for (U bad:{0u,2u}) {
        order=validOrder; order.first[field]=bad;
        NFS2_ASSERT(!pendingOrder(order)); ++orderingChecks;
    }
    order=validOrder; order.second[0]=2;
    NFS2_ASSERT(!pendingOrder(order)); ++orderingChecks;
    for (U field=1;field<5;++field) {
        order=validOrder; order.second[field]=1;
        NFS2_ASSERT(!pendingOrder(order)); ++orderingChecks;
    }
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc) {
    // A, B, every N=2 decision and all HOST decisions are exactly NET-4D2.
    if (!enabled.load() || !a->executionContextHeld(c) ||
        uint16_t(a->getMemory<uint16_t>(0x7a2276))==2 ||
        uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0)
        return net4d2::admit(a,c,pc);
    const Facts f=facts(a,c,pc);
    const auto deny=eligibility(f);
    if (deny!=Deny::None) { ++rejections[size_t(deny)]; return false; }
    static thread_local bool checked=false;
    if (!checked) {
        checked=true; checkNegativeFacts(f,current->initial);
        const auto before=grants.load(); x86::CPU wrongContext=c;
        NFS2_ASSERT(!admit(a,wrongContext,pc)); ++realNegatives;
        NFS2_ASSERT(!admit(a,c,0x4a6ab0)); ++realNegatives;
        { CallScope nested(a,c,0x49acb1); NFS2_ASSERT(!admit(a,c,pc)); ++realNegatives; }
        a->lockContext(c); NFS2_ASSERT(!admit(a,c,pc)); a->unlockContext(c); ++realNegatives;
        handingOff=true; NFS2_ASSERT(!admit(a,c,pc)); handingOff=false; ++realNegatives;
        NFS2_ASSERT(grants==before);
    }
    const auto saved=c;
    std::array<U,7> stack{};
    for (U i=0;i<stack.size();++i) stack[i]=a->getMemory<U>(c.ebp-8+4*i);
    handingOff=true;
    const auto waiting=net1::barriers::detail::handoff(a,c);
    handingOff=false;
    NFS2_ASSERT(std::memcmp(&saved,&c,sizeof c)==0);
    for (U i=0;i<stack.size();++i) NFS2_ASSERT(stack[i]==U(a->getMemory<U>(c.ebp-8+4*i)));
    if (!waiting) return false;
    ++grants;
    if (current->reports++<2) event("CLIENT-handoff",2,f.waiting);
    return true;
}
inline thread_local bool clearing=false;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc) {
    if (!a->executionContextHeld(c) || uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0) return;
    if (pc==0x4a6c40 && win32::MemMap::containsRange(c.edx,4) &&
        uint16_t(a->getMemory<uint16_t>(c.edx+2))==1) {
        NFS2_ASSERT(c.eax==0x7a22e8);
        const auto ordinal=++callbackOrdinal;
        NFS2_ASSERT(ordinal<=2); ++callbacks[ordinal-1]; event("EA-callback",ordinal,c.eax);
    }
    if (pc==0x4a6ccd && callbackOrdinal>0) {
        NFS2_ASSERT(callbackOrdinal<=2 && uint16_t(a->getMemory<uint16_t>(0x7a229c))==1);
        ++requests[callbackOrdinal-1]; event("request-published-native",callbackOrdinal,1);
    }
    auto* s=current;
    if (!s || s->phase!=1 || (s->site!=0x49acb1 && s->site!=0x49acc0)) return;
    const U leg=s->site==0x49acb1?0:1;
    if (pc==0x4a6c12) { NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a229c))==1); clearing=true; }
    if (pc==0x4a6c19 && clearing) {
        NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a229c))==0);
        ++consumed[leg]; clearing=false; event("request-consumed-native",leg+1,0);
    }
    if (pc==0x4a6c33) {
        NFS2_ASSERT(c.eax==0x7a22e8 && c.ebx==4 && consumed[leg]==1 && requests[leg]==1);
        ++replies[leg]; event("response-original-call",leg+1,c.eax);
    }
    if (pc==0x4a6c38) {
        NFS2_ASSERT(replies[leg]==1); ++returns[leg]; event("CLIENT-native-return",leg+1,0);
    }
}
inline const char* snapshot() {
    static std::string result;
    std::unique_lock<std::mutex> lock(historyMutex,std::try_to_lock);
    if (!lock.owns_lock()) return "{\"busy\":true}";
    std::ostringstream out;
    out<<"{\"enabled\":"<<(enabled?"true":"false")<<",\"granted\":"<<grants
       <<",\"negativeProjectionChecks\":"<<negatives<<",\"realNegativeChecks\":"<<realNegatives
       <<",\"orderingChecks\":"<<orderingChecks<<",\"rejections\":{";
    for (unsigned i=0;i<unsigned(Deny::Count);++i) { if(i) out<<','; out<<'"'<<reasons[i]<<"\":"<<rejections[i]; }
    out<<"},\"legs\":[";
    for (unsigned i=0;i<2;++i) {
        if(i) out<<',';
        out<<"{\"leg\":"<<i+1<<",\"callbacks\":"<<callbacks[i]<<",\"requests\":"<<requests[i]
           <<",\"consumed\":"<<consumed[i]<<",\"replies\":"<<replies[i]<<",\"returns\":"<<returns[i]<<'}';
    }
    out<<"],\"events\":[";
    bool first=true; for(const auto& e:history) { if(!first) out<<','; first=false; out<<e; }
    out<<"]}"; result=out.str(); return result.c_str();
}
}
extern "C" EMSCRIPTEN_KEEPALIVE void net4d2b_enable(unsigned mode) {
    NFS2_ASSERT(mode<=2 && !net4d2::started);
    net4d2_enable(mode!=0); net4d2b::enabled=mode==2;
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d2b_snapshot() { return net4d2b::snapshot(); }
