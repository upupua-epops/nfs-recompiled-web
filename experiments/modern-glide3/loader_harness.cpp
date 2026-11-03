// Isolated probe entry/tests only. Backend contracts are shared with the opt-in game preview.
#include "runtime_api.h"
#include <lib/mutex.h>
#include <video_selection_fixture.h>
// Link-only guard for the unused legacy-about helper in the shared menu
// adapter object. The Modern probe never registers or executes that driver.
namespace voodoo2a {void sub_aa4c60(win32::WinApplication*,x86::CPU&){std::fputs("Unexpected legacy driver in isolated video probe\n",stderr);std::abort();}}

namespace driver_probe {
static constexpr const char* driverPath="drivers\\nglide\\voodoo2a.dll";
static const char* mode;
static x86::reg32 driverHandle;
static unsigned reports;
static unsigned lifecycleReports;
static win32::DWORD lastSeverity;
static std::string lastReport;
static bool shutdownOnReport;

// ABI doubles are used ONLY by --abi. They are never installed for real-init.
static void reportDouble(win32::WinApplication*,x86::CPU&,win32::DWORD level,win32::LPCSTR text) {
    NFS2_ASSERT(level==0 || level==2); NFS2_ASSERT(!std::strcmp(text,"ABI callback fixture")); ++reports;
}
static void lifecycleRecorder(win32::WinApplication* app,x86::CPU& cpu,win32::DWORD level,win32::LPCSTR text) {
    NFS2_ASSERT(level==0 || level==2);NFS2_ASSERT(text && std::strlen(text)<1024);
    if(shutdownOnReport) glideShutdown(app,cpu);
    lastSeverity=level;lastReport=text;++lifecycleReports;
}
static win32::DWORD scalarDouble(win32::WinApplication*,x86::CPU&,win32::DWORD value,win32::Packed<const void> pointer,float number,win32::BYTE alpha) {
    NFS2_ASSERT(value==0x12345678 && x86::reg32(pointer)==0x400300 && number==1.5f && alpha==0x7f); return 0xaabbccdd;
}
static void call(win32::WinApplication& app,x86::CPU& cpu,x86::reg32 address,std::initializer_list<x86::reg32> arguments,bool stdcall=true) {
    const auto stack=cpu.esp; const auto registers=preserved(cpu);
    for(auto it=arguments.end();it!=arguments.begin();) {cpu.esp-=4;app.getMemory<x86::reg32>(cpu.esp)=*--it;}
    cpu.esp-=4; app.getMemory<x86::reg32>(cpu.esp)=0xdecafbad;
    cpu.ip=address; app.dynamic_call(address,cpu);
    NFS2_ASSERT(cpu.esp==stack-(stdcall?0:arguments.size()*4) && preserved(cpu)==registers);
}
static void moduleTests(DriverApp& app,x86::CPU& cpu) {
    using namespace win32; using namespace win32::kernel32;
    NFS2_ASSERT(GetCurrentThreadId(&app,cpu)!=0 && GetCurrentThreadId(&app,cpu)==Thread::currentThreadId());
    const std::string expected="C:\\drivers\\nglide\\voodoo2a.dll";
    auto* out=&app.getMemory<char>(0x400100);
    for(auto handle:{0u,1u,driverHandle}) {
        const std::string path=handle==driverHandle?expected:"C:\\nfs3-loader-harness.exe";
        std::memset(out,0x55,300);SetLastError(&app,cpu,4321);
        NFS2_ASSERT(GetModuleFileNameA(&app,cpu,handle,out,260)==path.size());
        NFS2_ASSERT(out==path && GetLastError(&app,cpu)==4321);
        for(unsigned size:{1u,4u,unsigned(path.size()),unsigned(path.size()+1)}) {
            std::memset(out,0x55,300);
            const auto result=GetModuleFileNameA(&app,cpu,handle,out,size);
            NFS2_ASSERT(out[size]==0x55 && out[std::min<size_t>(path.size(),size-1)]==0);
            NFS2_ASSERT(result==(size<=path.size()?size:path.size()));
            NFS2_ASSERT(std::string(out)==path.substr(0,size-1));
            if(size<=path.size()) NFS2_ASSERT(GetLastError(&app,cpu)==122);
        }
    }
    std::memset(out,0x55,300);
    NFS2_ASSERT(!GetModuleFileNameA(&app,cpu,driverHandle,out,0) && out[0]==0x55 && GetLastError(&app,cpu)==122);
    NFS2_ASSERT(!GetModuleFileNameA(&app,cpu,driverHandle,nullptr,16) && GetLastError(&app,cpu)==87);
    NFS2_ASSERT(!GetModuleFileNameA(&app,cpu,0xdeadbeef,out,260) && GetLastError(&app,cpu)==6);
    auto sibling=LoadLibraryA(&app,cpu,"C:\\drivers\\nglide\\glide3x.dll");
    NFS2_ASSERT(sibling && sibling!=driverHandle);
    NFS2_ASSERT(GetModuleFileNameA(&app,cpu,sibling,out,260)==std::strlen("C:\\drivers\\nglide\\glide3x.dll"));
    NFS2_ASSERT(!std::strcmp(out,"C:\\drivers\\nglide\\glide3x.dll"));
    FreeLibrary(&app,cpu,sibling);
    NFS2_ASSERT(GetModuleHandleA(&app,cpu,driverPath)==driverHandle);
    NFS2_ASSERT(GetModuleHandleA(&app,cpu,"VOODOO2A.DLL")==driverHandle);
    NFS2_ASSERT(GetModuleHandleA(&app,cpu,"c:\\DRIVERS\\NGLIDE\\VOODOO2A.DLL")==driverHandle);
    auto exportAddress=GetProcAddress(&app,cpu,driverHandle,Packed<const char>(0x400300));
    NFS2_ASSERT(exportAddress);
    FreeLibrary(&app,cpu,driverHandle);
    NFS2_ASSERT(!GetModuleFileNameA(&app,cpu,driverHandle,out,260) && GetLastError(&app,cpu)==6);
    NFS2_ASSERT(!LoadLibraryA(&app,cpu,"drivers\\other\\voodoo2a.dll") && GetLastError(&app,cpu)==126);
    std::puts("DRIVER-MODULES-PASS: real bound image handle/path, exports, main module, bounded/truncated buffers, invalid/closed handles and unrelated same basename rejection");
}
static void abiTests(DriverApp& app,x86::CPU& cpu) {
    using namespace win32;
    static_assert(sizeof(MEMORY_BASIC_INFORMATION)==28,"Guest VirtualQuery ABI");
    cpu.ebx=0x1122;cpu.esi=0x3344;cpu.edi=0x5566;cpu.ebp=0x7788;
    call(app,cpu,0x1001010,{driverHandle,1,0});NFS2_ASSERT(cpu.eax==1 && app.getMemory<x86::reg32>(0x10127cc)==driverHandle);
    app.registerMethod(0x70010001,{"reportDouble",&Wrapper<decltype(&reportDouble),&reportDouble>::stdcall});
    app.getMemory<x86::reg32>(0x100fcec)=0x70010001;
    std::strcpy(&app.getMemory<char>(0x400380),"ABI callback fixture");
    for(unsigned fatal:{0u,1u}) {cpu.eax=0x400380;cpu.edx=fatal;cpu.ecx=0x9999;call(app,cpu,0x1001880,{});NFS2_ASSERT(cpu.ecx==0x9999);}
    NFS2_ASSERT(reports==2);
    app.registerMethod(0x70010002,{"scalarDouble",&Wrapper<decltype(&scalarDouble),&scalarDouble>::stdcall});
    call(app,cpu,0x70010002,{0x12345678,0x400300,0x3fc00000,0xabcdef7f});NFS2_ASSERT(cpu.eax==0xaabbccdd);
    std::puts("DRIVER-ABI-PASS: translated module callback RET12, register-ABI Glide error callback to stdcall report RET8, pointer/float/byte/return packing, stack and nonvolatile registers; doubles only, NOT real driver initialization");
}
static void tlsTests(DriverApp& app,x86::CPU& cpu) {
    using namespace win32;using namespace win32::kernel32;
    std::array<DWORD,64> slots;
    for(unsigned i=0;i<64;++i) {slots[i]=runtimeTlsAlloc(&app,cpu);NFS2_ASSERT(slots[i]==i);}
    NFS2_ASSERT(runtimeTlsAlloc(&app,cpu)==0xffffffff && GetLastError(&app,cpu)==8);
    const auto thread=cpu.efs;SetLastError(&app,cpu,1234);
    NFS2_ASSERT(!runtimeTlsGetValue(&app,cpu,3) && GetLastError(&app,cpu)==0);
    NFS2_ASSERT(runtimeTlsSetValue(&app,cpu,3,Packed<void>(0xfedcba98)));
    app.tls.start(thread+4096);cpu.efs=thread+4096;
    NFS2_ASSERT(!runtimeTlsGetValue(&app,cpu,3));
    NFS2_ASSERT(runtimeTlsSetValue(&app,cpu,3,Packed<void>(42)));
    cpu.efs=thread;NFS2_ASSERT(runtimeTlsGetValue(&app,cpu,3)==0xfedcba98);
    NFS2_ASSERT(runtimeTlsFree(&app,cpu,3));NFS2_ASSERT(!runtimeTlsFree(&app,cpu,3) && GetLastError(&app,cpu)==87);
    NFS2_ASSERT(runtimeTlsAlloc(&app,cpu)==3 && !runtimeTlsGetValue(&app,cpu,3));
    cpu.efs=thread+4096;NFS2_ASSERT(!runtimeTlsGetValue(&app,cpu,3));
    app.tls.finish(cpu.efs);app.tls.start(cpu.efs);NFS2_ASSERT(!runtimeTlsGetValue(&app,cpu,3));
    cpu.efs=thread;NFS2_ASSERT(!runtimeTlsGetValue(&app,cpu,64) && GetLastError(&app,cpu)==87);
    NFS2_ASSERT(!runtimeTlsSetValue(&app,cpu,64,Packed<void>(1)));
    for(auto slot:slots) NFS2_ASSERT(runtimeTlsFree(&app,cpu,slot));
    app.tls.finish(thread+4096);NFS2_ASSERT(app.tls.contextCount()==1);
    std::puts("DRIVER-TLS-PASS: 64 slots, exhaustion, zero/error distinction, per-context opaque values, invalid/free/reuse and thread retirement; explicit interleaving, no fake allocation successes");
}
static void glideTests(DriverApp& app,x86::CPU& cpu) {
    using namespace win32;
    auto* library=Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    const auto invoke=[&](const char* name,std::initializer_list<x86::reg32> args) {
        const auto symbol=(*library)[name];NFS2_ASSERT(symbol.first);call(app,cpu,symbol.first,args);
    };
    const auto get=[&](x86::reg32 parameter,x86::reg32 length,x86::reg32 out) {invoke("_grGet@12",{parameter,length,out});};
    NFS2_ASSERT(!app.glide.initialized() && !app.glide.callback() && app.glide.selected()==-1);
    app.getMemory<x86::reg32>(0x400200)=0x12345678;app.getMemory<x86::reg32>(0x400204)=0x87654321;
    // NUM_BOARDS is legal before initialization in the released Glide contract.
    get(0x0f,4,0x400200);NFS2_ASSERT(cpu.eax==4 && app.getMemory<x86::reg32>(0x400200)==0);
    NFS2_ASSERT(app.getMemory<x86::reg32>(0x400204)==0x87654321);
    invoke("_grSstSelect@4",{0});NFS2_ASSERT(!app.glide.initialized() && app.glide.selected()==-1);
    invoke("_grErrorSetCallback@4",{0x1001881});NFS2_ASSERT(!app.glide.callback());
    app.registerMethod(0x70010003,{"lifecycleRecorder (ABI double)",&Wrapper<decltype(&lifecycleRecorder),&lifecycleRecorder>::stdcall});
    app.getMemory<x86::reg32>(0x100fcec)=0x70010003;
    cpu.eax=0xface1234;invoke("_grErrorSetCallback@4",{0x1001880});
    NFS2_ASSERT(cpu.eax==0xface1234 && app.glide.callback()==0x1001880);
    cpu.eax=0xface1234;invoke("_grGlideInit@0",{});NFS2_ASSERT(cpu.eax==0xface1234);
    invoke("_grGlideInit@0",{});NFS2_ASSERT(cpu.eax==0xface1234 && app.glide.generation()==1 && app.glide.callback()==0x1001880);
    invoke("_grDisable@4",{4});NFS2_ASSERT(app.glide.logoEnabled()==false && !app.graphics);
    for(x86::reg32 length:{0u,1u,3u,8u,16u,0xffffffffu}) {
        app.getMemory<x86::reg32>(0x400200)=0x12345678;
        get(0x0f,length,0x400200);NFS2_ASSERT(!cpu.eax && app.getMemory<x86::reg32>(0x400200)==0x12345678);
    }
    for(x86::reg32 out:{0u,0x100d9feu,0xfffffffcu}) {get(0x0f,4,out);NFS2_ASSERT(!cpu.eax);}
    for(x86::reg32 parameter:{0u,0x2bu,0x1000u,0xffffffffu}) {
        app.getMemory<x86::reg32>(0x400200)=0x12345678;
        get(parameter,4,0x400200);NFS2_ASSERT(!cpu.eax && app.getMemory<x86::reg32>(0x400200)==0x12345678);
    }
    get(0x0f,4,0x400ffc);NFS2_ASSERT(cpu.eax==4 && app.getMemory<x86::reg32>(0x400ffc)==0);
    for(x86::reg32 index:{0xffffffffu,0u,1u}) {
        cpu.eax=0xface1234;invoke("_grSstSelect@4",{index});NFS2_ASSERT(cpu.eax==0xface1234 && app.glide.selected()==-1);
    }
    NFS2_ASSERT(lifecycleReports==16 && lastSeverity==2 && lastReport.find("grSstSelect")!=std::string::npos);
    invoke("_grErrorSetCallback@4",{0xdeadbeef});NFS2_ASSERT(app.glide.callback()==0x1001880 && lifecycleReports==17);
    // Fatal flag ABI check only: the recorder returns; no fatal operation is
    // requested by this unit test. Real unsupported calls still abort.
    const x86::CPU before=cpu;dispatchError(&app,cpu,"fatal callback ABI flag fixture",true);
    NFS2_ASSERT(lastSeverity==0 && !std::memcmp(&before,&cpu,sizeof(cpu)));
    cpu.eax=0xface1234;invoke("_grGlideShutdown@0",{});NFS2_ASSERT(cpu.eax==0xface1234);
    NFS2_ASSERT(!app.glide.initialized() && app.glide.callback()==0x1001880 && app.glide.selected()==-1);
    const auto count=lifecycleReports;get(0xffffffff,4,0x400200);NFS2_ASSERT(!cpu.eax && lifecycleReports==count+1);
    invoke("_grGlideShutdown@0",{});invoke("_grGlideInit@0",{});
    NFS2_ASSERT(app.glide.generation()==2 && app.glide.callback()==0x1001880);
    invoke("_grErrorSetCallback@4",{0x1001880});shutdownOnReport=true;
    invoke("_grSstSelect@4",{0});shutdownOnReport=false;
    NFS2_ASSERT(!app.glide.initialized() && app.glide.callback()==0x1001880 && lastReport.find("grSstSelect")!=std::string::npos);
    invoke("_grGlideInit@0",{});NFS2_ASSERT(app.glide.generation()==3);
    invoke("_grErrorSetCallback@4",{0x1001880});invoke("_grErrorSetCallback@4",{0});
    NFS2_ASSERT(!app.glide.callback());const auto disabledCount=lifecycleReports;
    get(0xffffffff,4,0x400200);NFS2_ASSERT(!cpu.eax && lifecycleReports==disabledCount);
    invoke("_grGlideShutdown@0",{});
    std::puts("DRIVER-GLIDE-STATE-PASS: lifecycle/reinit/shutdown, actual registered Watcom callback via labeled recorder, void ABI, exact query bytes and guarded buffers, no-context device rejection; no fabricated graphics capabilities");
}
static void identityTests(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    const auto get=[&](x86::reg32 selector) {
        call(app,cpu,(*library)["_grGetString@4"].first,{selector});return cpu.eax;
    };
    std::array<x86::reg32,5> pointers;
    for(unsigned i=0;i<5;++i) {
        pointers[i]=get(0xa0+i);const auto* expected=BackendIdentity::strings[i];
        NFS2_ASSERT(pointers[i] && win32::MemMap::containsRange(pointers[i],std::strlen(expected)+1));
        NFS2_ASSERT(!std::strcmp(&app.getMemory<char>(pointers[i]),expected));
        NFS2_ASSERT(get(0xa0+i)==pointers[i]);
    }
    call(app,cpu,(*library)["_grGlideInit@0"].first,{});
    call(app,cpu,(*library)["_grGlideShutdown@0"].first,{});
    for(unsigned i=0;i<5;++i) NFS2_ASSERT(get(0xa0+i)==pointers[i]);
    x86::reg32 error=0;
    for(auto selector:{0u,0x9fu,0xa5u,0xffffffffu}) {
        const auto pointer=get(selector);NFS2_ASSERT(!std::strcmp(&app.getMemory<char>(pointer),"ERROR"));
        if(error) NFS2_ASSERT(pointer==error);error=pointer;
    }
    // Execute the pinned native strcmp, not a host approximation of its test.
    for(x86::reg32 record=0x10018b0;record<0x10018d0;record+=8) {
        cpu.eax=pointers[1];cpu.edx=app.getMemory<x86::reg32>(record);
        call(app,cpu,0x10047c0,{});NFS2_ASSERT(x86::sreg32(cpu.eax)!=0);
    }
    NFS2_ASSERT(app.getMemory<x86::reg32>(0x10018d4)==0x104);
    for(auto needle:{0x100f478u,0x1010cf8u}) {
        cpu.eax=pointers[0];cpu.edx=needle;call(app,cpu,0x1004870,{});NFS2_ASSERT(!cpu.eax);
    }
    // Positive parser controls are test strings only, never advertised extensions.
    std::strcpy(&app.getMemory<char>(0x400500)," PALETTE6666 PIXEXT ");
    for(auto needle:{0x100f478u,0x1010cf8u}) {
        cpu.eax=0x400500;cpu.edx=needle;call(app,cpu,0x1004870,{});NFS2_ASSERT(cpu.eax);
    }
    NFS2_ASSERT(app.getMemory<x86::reg8>(0x1010380+'3'+1)&0x20);
    cpu.eax=pointers[4];cpu.edx=0x100f4a0;call(app,cpu,0x10047c0,{});
    NFS2_ASSERT(x86::sreg32(cpu.eax)>0); // Native lexicographic heuristic: suffix is experimental subset, not full conformance.
    x86::reg32 retired=0;
    {GuestIdentityStrings owned;retired=owned.get(app,0xa1);NFS2_ASSERT(win32::MemMap::containsRange(retired,16));}
    NFS2_ASSERT(!win32::MemMap::containsRange(retired,1));
    std::puts("DRIVER-IDENTITY-PASS: typed guest pointers, selectors/ERROR, stable library lifetime, scoped storage cleanup, actual hardware/extension/version comparators; no Voodoo identity or extension claim");
}
static void catalogTests(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    NFS2_ASSERT(app.glide.catalog().evidence()==BackendCatalog::Evidence::ControlledTestProvider);
    NFS2_ASSERT(!app.glide.catalog().operational() && !app.glide.catalog().contextVerified());
    std::fputs("[test-provider] controlled catalog and byte budgets; no THRASH initialization, GPU or operational backend\n",stderr);
    auto* library=win32::Library::findLibrary("glide3x.dll");
    const auto query=[&](x86::reg32 selector,x86::reg32 bytes=4) {
        app.getMemory<x86::reg32>(0x400200)=0x12345678;app.getMemory<x86::reg32>(0x400204)=0x87654321;
        call(app,cpu,(*library)["_grGet@12"].first,{selector,bytes,0x400200});
        NFS2_ASSERT(app.getMemory<x86::reg32>(0x400204)==0x87654321);
    };
    query(0x0f);NFS2_ASSERT(cpu.eax==4 && app.getMemory<x86::reg32>(0x400200)==1);
    query(0x0c);NFS2_ASSERT(!cpu.eax && app.getMemory<x86::reg32>(0x400200)==0x12345678);
    call(app,cpu,(*library)["_grGlideInit@0"].first,{});
    query(0x0c);NFS2_ASSERT(cpu.eax==4 && app.glide.selected()==0 && app.getMemory<x86::reg32>(0x400200)==8*1024*1024);
    for(auto invalid:{0xffffffffu,1u}) {call(app,cpu,(*library)["_grSstSelect@4"].first,{invalid});NFS2_ASSERT(app.glide.selected()==0);}
    call(app,cpu,(*library)["_grSstSelect@4"].first,{0});NFS2_ASSERT(app.glide.selected()==0);
    query(0x11);NFS2_ASSERT(cpu.eax==4 && app.getMemory<x86::reg32>(0x400200)==1);
    query(0x0c);NFS2_ASSERT(cpu.eax==4 && app.getMemory<x86::reg32>(0x400200)==8*1024*1024);
    query(0x0e);NFS2_ASSERT(!cpu.eax && app.getMemory<x86::reg32>(0x400200)==0x12345678);
    query(0x0c,8);NFS2_ASSERT(!cpu.eax && app.getMemory<x86::reg32>(0x400200)==0x12345678);
    call(app,cpu,(*library)["_grGlideShutdown@0"].first,{});
    query(0x0c);NFS2_ASSERT(!cpu.eax && app.glide.selected()==-1);
    NFS2_ASSERT(!BackendCatalog::controlled({{0,1,std::nullopt}}));
    NFS2_ASSERT(!BackendCatalog::controlled({{1,-1,std::nullopt}}));
    NFS2_ASSERT(!BackendCatalog::controlled({{1,1,-1}}));
    auto zero=BackendCatalog::controlled({{1,0,0}});NFS2_ASSERT(zero);
    Environment fixture(*zero);fixture.initialize();NFS2_ASSERT(fixture.select(0));
    int32_t value=-1;NFS2_ASSERT(fixture.query(0x0e,value)==Environment::Query::Value && value==0);
    BackendCatalog headless;NFS2_ASSERT(headless.count()==0 && !headless.operational() && !headless.contextVerified());
    std::puts("DRIVER-CATALOG-PASS: labeled synthetic provider only; device selection, chip counts vs bytes, unavailable vs zero, invalid budgets, shutdown coherence; not backend capabilities");
}
#include "lfb_probe.h"
static void webglContractTests(DriverApp& app,x86::CPU& cpu) {
    auto discovered=driver_glide3::BackendCatalog::discovery(*app.graphics,app.textures.budget());
    NFS2_ASSERT(discovered && discovered->count()==1 && !discovered->contextVerified() && discovered->resourceProfileVerified());
    driver_glide3::Environment transition(*discovered);transition.initialize();
    NFS2_ASSERT(transition.setCallback(0x1001880,true));const auto generation=transition.generation();
    auto actual=driver_glide3::BackendCatalog::measured(*app.graphics,app.textures.budget());
    NFS2_ASSERT(actual && transition.attachVerifiedCatalog(*actual));
    NFS2_ASSERT(transition.generation()==generation && transition.selected()==0 && transition.callback()==0x1001880);
    NFS2_ASSERT(!transition.attachVerifiedCatalog(driver_glide3::BackendCatalog{}));
    NFS2_ASSERT(app.graphics && app.glide.catalog().contextVerified());
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    const auto invoke=[&](const char* name,std::initializer_list<x86::reg32> args) {call(app,cpu,(*library)[name].first,args);};
    invoke("_grSstWinOpen@28",{0x2001d,7,0,0,0,2,1});NFS2_ASSERT(!cpu.eax); // before init
    invoke("_grGlideInit@0",{});
    NFS2_ASSERT(app.graphics->partialFailureTest());
    invoke("_grTexMinAddress@4",{0});NFS2_ASSERT(cpu.eax==0);
    invoke("_grTexMaxAddress@4",{0});NFS2_ASSERT(cpu.eax==app.textures.budget()-16);
    invoke("_grTexCalcMemRequired@16",{0,8,0,10});NFS2_ASSERT(cpu.eax==174768);
    for(const auto& mode:driver_glide3::Modes) for(unsigned aux:{0u,1u}) {
        invoke("_grSstWinOpen@28",{0x2001d,x86::reg32(mode.code),0,0,0,2,aux});const auto token=cpu.eax;NFS2_ASSERT(token);
        invoke("_grGet@12",{0x26,16,0x400600});NFS2_ASSERT(cpu.eax==16 && app.getMemory<x86::sreg32>(0x400608)==mode.width);
        invoke("_grSstWinOpen@28",{0x2001d,7,0,0,0,2,1});NFS2_ASSERT(!cpu.eax && app.graphics->token()==token);
        if(aux)NFS2_ASSERT(app.graphics->pattern());
        invoke("_grSstWinClose@4",{token+1});NFS2_ASSERT(!cpu.eax && app.graphics->token()==token);
        invoke("_grSstWinClose@4",{token});NFS2_ASSERT(cpu.eax && !app.graphics->token());
        invoke("_grSstWinClose@4",{token});NFS2_ASSERT(!cpu.eax);
    }
    for(const auto request:std::vector<std::array<x86::reg32,7>>{{0,7,0,0,0,2,1},{0x2001d,12,0,0,0,2,1},{0x2001d,7,1,0,0,2,1},{0x2001d,7,0,1,0,2,1},{0x2001d,7,0,0,1,2,1},{0x2001d,7,0,0,0,3,1}}) {
        call(app,cpu,(*library)["_grSstWinOpen@28"].first,{request[0],request[1],request[2],request[3],request[4],request[5],request[6]});NFS2_ASSERT(!cpu.eax && !app.graphics->token());
    }
    invoke("_grSstWinOpen@28",{0x2001d,7,0,0,0,2,1});NFS2_ASSERT(cpu.eax);
    invoke("_grGlideShutdown@0",{});NFS2_ASSERT(!app.graphics->token());
    invoke("_grGlideInit@0",{});invoke("_grSstWinOpen@28",{0x2001d,7,0,0,0,2,1});NFS2_ASSERT(cpu.eax);
    NFS2_ASSERT(app.graphics->pattern());surfaceContractTests(app,cpu);
    const auto token=app.graphics->token();invoke("_grSstWinClose@4",{token});
    app.graphics->destroy();
    NFS2_ASSERT(discovered->count()==1 && !discovered->contextVerified() && transition.exposedBoards()==0);
    std::puts("DRIVER-DISCOVERY-LIFETIME-PASS: owned capability snapshot survives retired measurement context; attached live catalog expires; selection/callback preserved");
    std::puts("DRIVER-WEBGL-CONTRACTS-PASS: actual WebGL2, repeated open/close/shutdown, typed wrappers, valid/invalid requests, FBOs and synthetic color/depth; no THRASH/game drawing");
}
#include "argb1555_probe.h"
#include "argb4444_probe.h"
#include "raster_contract_probe.h"
#include "recorded_sky_probe.h"
#include "fog_probe.h"
#include "line_probe.h"
#include "draw_probe.h"
#include "diagnostic_overhead_probe.h"
#include "query_cache_probe.h"
#include "tmu_reuse_probe.h"
#include "menu_sequence_probe.h"
#include "dispatch_scope_probe.h"
#include "serialized_state_probe.h"
#include "batch_submission_probe.h"
#include "triangle_cost_probe.h"
#include "video_mode_probe.h"

static void entry(win32::WinApplication* base,x86::CPU& cpu) {
    auto& app=*static_cast<DriverApp*>(base);
    app.tls.start(cpu.efs);
    const auto thread=win32::Thread::currentThreadId();
    const auto apiThread=win32::kernel32::GetCurrentThreadId(base,cpu);
    NFS2_ASSERT(thread && thread==apiThread && app.tls.contextCount()==1);
    std::fprintf(stderr,"[harness-thread] enter runtimeId=%u apiId=%u fs=0x%x registeredTLS=1\n",thread,apiThread,cpu.efs);
    NFS2_ASSERT(app.bindLibraryPath(driverPath,"modern_glide3_thrash.dll"));
    // Partial lifecycle/query provider; every absent contract remains fatal.
    // nGlide establishes the sibling path; none of its code is translated/run.
    NFS2_ASSERT(app.bindLibraryPath("drivers\\nglide\\glide3x.dll","glide3x.dll"));
    driverHandle=win32::kernel32::LoadLibraryA(&app,cpu,driverPath);NFS2_ASSERT(driverHandle);
    std::strcpy(&app.getMemory<char>(0x400300),"_THRASH_init@0");
    if(!std::strcmp(mode,"--webgl-contracts")) webglContractTests(app,cpu);
    else if(!std::strcmp(mode,"--modules")) moduleTests(app,cpu);
    else if(!std::strcmp(mode,"--abi")) abiTests(app,cpu);
    else if(!std::strcmp(mode,"--tls")) tlsTests(app,cpu);
    else if(!std::strcmp(mode,"--glide-tests")) glideTests(app,cpu);
    else if(!std::strcmp(mode,"--identity-tests")) identityTests(app,cpu);
    else if(!std::strcmp(mode,"--catalog-tests")) catalogTests(app,cpu);
    else if(!std::strcmp(mode,"--glide-query-missing")) {
        const auto symbol=(*win32::Library::findLibrary("glide3x.dll"))["_grGet@12"];
        call(app,cpu,symbol.first,{0x0b,4,0x400200});std::abort();
    }
    else {
        cpu.ebx=0x11223344;cpu.esi=0x22334455;cpu.edi=0x33445566;cpu.ebp=0x44556677;
        std::fprintf(stderr,"[driver-init] DllMain PROCESS_ATTACH handle=0x%x; real CRT, no ABI doubles\n",driverHandle);
        call(app,cpu,0x1004342,{driverHandle,1,0});
        NFS2_ASSERT(cpu.eax);
        std::fprintf(stderr,"[driver-init] DllMain returned=0x%x, savedModule=0x%x; calling THRASH_init\n",cpu.eax,x86::reg32(app.getMemory<x86::reg32>(0x10127cc)));
        if(!std::strcmp(mode,"--webgl-real")) {
            call(app,cpu,0x1001d50,{});
            std::fprintf(stderr,"[driver-availability] THRASH_is score=%u; native version heuristic, NOT full Glide conformance\n",cpu.eax);
            NFS2_ASSERT(cpu.eax==95);
        }
        const auto init=win32::kernel32::GetProcAddress(&app,cpu,driverHandle,win32::Packed<const char>(0x400300));
        if(!std::strcmp(mode,"--webgl-draw-sampling") || !std::strcmp(mode,"--webgl-draw-timing") || !std::strcmp(mode,"--webgl-active-texture") || !std::strcmp(mode,"--webgl-video-modes") || !std::strcmp(mode,"--webgl-triangle-cost") || !std::strcmp(mode,"--webgl-dispatch-sampling")) {
            // Match real NFS module discovery: about constructs the info block
            // BEFORE init populates its dynamic resolution table.
            call(app,cpu,0x1001bb0,{});NFS2_ASSERT(cpu.eax==0x100fd10);
            std::fputs("[video-native-order] DllMain -> THRASH_about -> THRASH_init -> THRASH_about; no table injection\n",stderr);
        }
        NFS2_ASSERT(init); call(app,cpu,init,{});
        std::fprintf(stderr,"[driver-init-complete] THRASH_init result=%u; no game/frame run\n",cpu.eax);
        if(!std::strcmp(mode,"--real-init")) {std::fputs("Headless driver must stop before context-dependent queries\n",stderr);std::abort();}
        NFS2_ASSERT(cpu.eax==1 && app.graphics && app.graphics->verified());
        if(!std::strcmp(mode,"--webgl-video-modes"))driverVideoModeProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-draw-sampling"))driverTriangleCostProbe(app,cpu,false,false,false,true);
        else if(!std::strcmp(mode,"--webgl-draw-sampling-contract"))driverBatchSubmissionProbe(app,cpu,false,false,false,false,false,false,true);
        else if(!std::strcmp(mode,"--webgl-draw-timing"))driverTriangleCostProbe(app,cpu,false,false,true);
        else if(!std::strcmp(mode,"--webgl-draw-timing-contract"))driverBatchSubmissionProbe(app,cpu,false,false,false,false,false,true);
        else if(!std::strcmp(mode,"--webgl-active-texture-contract"))driverBatchSubmissionProbe(app,cpu,false,false,false,false,true);
        else if(!std::strcmp(mode,"--webgl-active-texture"))driverTriangleCostProbe(app,cpu,false,true);
        else if(!std::strcmp(mode,"--webgl-dispatch-sampling"))driverTriangleCostProbe(app,cpu,true);
        else if(!std::strcmp(mode,"--webgl-triangle-cost"))driverTriangleCostProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-range-validation"))driverBatchSubmissionProbe(app,cpu,false,false,false,true);
        else if(!std::strcmp(mode,"--webgl-cost-audit"))driverBatchSubmissionProbe(app,cpu,false,false,true);
        else if(!std::strcmp(mode,"--webgl-sampler-state"))driverBatchSubmissionProbe(app,cpu,false,true);
        else if(!std::strcmp(mode,"--webgl-state-delta"))driverBatchSubmissionProbe(app,cpu,true);
        else if(!std::strcmp(mode,"--webgl-batch-submission"))driverBatchSubmissionProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-serialized-state"))driverSerializedStateProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-dispatch-scope"))driverDispatchScopeProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-tmu-reuse"))driverTMUReuseProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-menu-sequence"))driverMenuSequenceProbe(app,cpu);
        else if(!std::strcmp(mode,"--webgl-query-contracts") || !std::strcmp(mode,"--webgl-query-fault"))driverQueryCacheProbe(app,cpu,!std::strcmp(mode,"--webgl-query-fault"));
        else if(!std::strcmp(mode,"--webgl-benchmark"))driverDiagnosticBenchmark(app,cpu);
        else if(!std::strcmp(mode,"--webgl-pattern") || !std::strcmp(mode,"--webgl-fixture")) driverDrawProbe(app,cpu,!std::strcmp(mode,"--webgl-pattern"));
        else {
        // Consumer preconditions through REAL exported APIs: window state25,
        // no game callbacks, enumerated mode index1 (640x480), 2 colors/1 aux.
        call(app,cpu,0x1002ab0,{25,0x2001d});NFS2_ASSERT(cpu.eax==1);
        std::fprintf(stderr,"[driver-open-request] THRASH_setvideomode(index1,colors2,aux1), window state25=0x2001d; no menu navigation\n");
        call(app,cpu,0x1002400,{1,2,1});
        std::fprintf(stderr,"[driver-open-return] result=%u; normal mode initialized, no game frame\n",cpu.eax);
        NFS2_ASSERT(cpu.eax==1);
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        std::puts("DRIVER-NORMAL-MODE-PASS: normal THRASH_setvideomode + restore; no game frame");
        }
    }
#ifdef GLIDE3_GRAPHICS_AUDIT_PROBE
    std::fprintf(stderr,"[graphics-audit-probe] %s\n",driver_glide3::graphics_audit::bank.json().c_str());
#endif
    app.tls.finish(cpu.efs);
    NFS2_ASSERT(app.tls.contextCount()==0);
    std::fprintf(stderr,"[harness-thread] leave runtimeId=%u fs=0x%x registeredTLS=0\n",thread,cpu.efs);
    cpu.esp+=4;
}
}

int main(int argc,char** argv) {
    driver_glide3::cost::initialize();
#ifdef GLIDE3_GRAPHICS_AUDIT_PROBE
    driver_glide3::graphics_audit::requested=true;driver_glide3::graphics_audit::applyRequest();
#endif
    driver_glide3::diagnostics::verbose=argc>2 && std::strcmp(argv[2],"--diagnostics-verbose")==0;
    driver_glide3::diagnostics::primitiveChecks=!(argc>2 && std::strcmp(argv[2],"--frame-checks")==0);
    using namespace driver_probe;
    std::fprintf(stderr,"[probe-build] %s; isolated DLL/context only, no game main\n",GLIDE3_PROBE_ID);
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    win32::File::setDataDirectory("/reference/");win32::File::setCdDirectory("/reference/");
    mode=argc>1?argv[1]:"--real-init";
    if(std::strcmp(mode,"--webgl-draw-sampling") && std::strcmp(mode,"--webgl-draw-sampling-contract") && std::strcmp(mode,"--webgl-draw-timing") && std::strcmp(mode,"--webgl-draw-timing-contract") && std::strcmp(mode,"--webgl-active-texture-contract") && std::strcmp(mode,"--webgl-active-texture") && std::strcmp(mode,"--webgl-dispatch-sampling") && std::strcmp(mode,"--webgl-triangle-cost") && std::strcmp(mode,"--webgl-range-validation") && std::strcmp(mode,"--webgl-cost-audit") && std::strcmp(mode,"--webgl-sampler-state") && std::strcmp(mode,"--modules") && std::strcmp(mode,"--abi") && std::strcmp(mode,"--tls") && std::strcmp(mode,"--glide-tests") && std::strcmp(mode,"--identity-tests") && std::strcmp(mode,"--catalog-tests") && std::strcmp(mode,"--glide-query-missing") && std::strcmp(mode,"--real-init") && std::strcmp(mode,"--webgl-real") && std::strcmp(mode,"--webgl-contracts") && std::strcmp(mode,"--webgl-pattern") && std::strcmp(mode,"--webgl-fixture") && std::strcmp(mode,"--webgl-benchmark") && std::strcmp(mode,"--webgl-query-contracts") && std::strcmp(mode,"--webgl-query-fault") && std::strcmp(mode,"--webgl-tmu-reuse") && std::strcmp(mode,"--webgl-menu-sequence") && std::strcmp(mode,"--webgl-dispatch-scope") && std::strcmp(mode,"--webgl-serialized-state") && std::strcmp(mode,"--webgl-batch-submission") && std::strcmp(mode,"--webgl-state-delta") && std::strcmp(mode,"--webgl-video-modes")) {
        std::fputs("Use --modules, --abi, --tls, --glide-tests, --identity-tests, --catalog-tests, --glide-query-missing or --real-init; no game entry exists\n",stderr);SDL_Quit();return 2;
    }
    win32::Library diagnostic("glide3x.dll");registerGlideContracts(diagnostic);
    driver_glide3::BackendCatalog catalog;
    if(!std::strcmp(mode,"--catalog-tests")) {
        auto fixture=driver_glide3::BackendCatalog::controlled({{1,8*1024*1024,std::nullopt}});NFS2_ASSERT(fixture);
        catalog=std::move(*fixture);
    }
    driver_glide3::WebGLDevice graphics;
    const bool webMode=!std::strcmp(mode,"--webgl-draw-sampling") || !std::strcmp(mode,"--webgl-draw-sampling-contract") || !std::strcmp(mode,"--webgl-draw-timing") || !std::strcmp(mode,"--webgl-draw-timing-contract") || !std::strcmp(mode,"--webgl-active-texture-contract") || !std::strcmp(mode,"--webgl-active-texture") || !std::strcmp(mode,"--webgl-dispatch-sampling") || !std::strcmp(mode,"--webgl-triangle-cost") || !std::strcmp(mode,"--webgl-range-validation") || !std::strcmp(mode,"--webgl-cost-audit") || !std::strcmp(mode,"--webgl-sampler-state") || !std::strcmp(mode,"--webgl-video-modes") || !std::strcmp(mode,"--webgl-real") || !std::strcmp(mode,"--webgl-contracts") || !std::strcmp(mode,"--webgl-pattern") || !std::strcmp(mode,"--webgl-fixture") || !std::strcmp(mode,"--webgl-benchmark") || !std::strcmp(mode,"--webgl-query-contracts") || !std::strcmp(mode,"--webgl-query-fault") || !std::strcmp(mode,"--webgl-tmu-reuse") || !std::strcmp(mode,"--webgl-menu-sequence") || !std::strcmp(mode,"--webgl-dispatch-scope") || !std::strcmp(mode,"--webgl-serialized-state") || !std::strcmp(mode,"--webgl-batch-submission") || !std::strcmp(mode,"--webgl-state-delta");
    if(webMode) {
        if(!graphics.probe()) {std::fputs("[webgl-probe-failed] No real verified provider; NOT a claim about other browsers/devices\n",stderr);SDL_Quit();return 3;}
        auto measured=driver_glide3::BackendCatalog::measured(graphics,driver_glide3::TextureArena::DefaultBudget);
        NFS2_ASSERT(measured);catalog=std::move(*measured);
    }
    { DriverApp app(std::move(catalog));app.graphics=webMode?&graphics:nullptr;diagnostic.registerSymbols(&app);
#ifdef GLIDE3_FAIR_EXECUTION_PROBE
      app.enableFairExecutionAdmission();
      std::fputs("[harness-vm] FIFO execution admission, real SDL VM and graphics retirement; synthetic workload, not the game\n",stderr);
#endif
      app.registerMethod(0x70010000,{"isolated-driver-entry",entry});
      x86::CPU cpu{};app.runThread(cpu,0x70010000); }
    SDL_Quit();return 0;
}
