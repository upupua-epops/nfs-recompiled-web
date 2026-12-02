#include <lib/diagnostic_logging.h>
#include <lib/nativewaitaudit.h>
#include <lib/webperformance.h>
#include <lib/pauseaudit.h>
#include <lib/winapp.h>
#include <lib/mutex.h>
#include <lib/event.h>
#include <lib/thread.h>
#include <lib/library.h>
#include <lib/file.h>
#ifdef __EMSCRIPTEN__
#include <lib/timer.h>
#endif
#include <lib/registry.h>
#include <winapi/types.h>
#include <SDL3/SDL.h>
#include <x86.h>

#include <winapi/dsetup.h>
#include <winapi/ddraw.h>
#include <winapi/glide2x.h>
#include <algorithm>

namespace win32
{

static x86::reg32 s_resourceIndex;
static SDL_AtomicInt s_resourceCount;

GenericResource::GenericResource()
    :   m_resourceIndex(0)
{
    SDL_AddAtomicInt(&s_resourceCount, 1);
}

GenericResource::~GenericResource()
{
    NFS2_ASSERT(m_resourceIndex == 0);
    SDL_AddAtomicInt(&s_resourceCount, -1);
}

void GenericResource::setResourceIndex(x86::reg32 resourceIndex)
{
    NFS2_ASSERT(!resourceIndex || !m_resourceIndex);
    m_resourceIndex = resourceIndex;
}

x86::reg32 GenericResource::getResourceIndex() const
{
    return m_resourceIndex;
}


WinApplication::WinApplication(const char* appName, x86::reg32 baseAddress, const std::vector<Section>& sections)
    :   m_memory(MemMap::init(baseAddress, sections))
    ,   m_appName(new MemMap(4096))
    ,   m_appNameW(new MemMap(4096))
    ,   m_env(new MemMap(4096))
    ,   m_executionContext(new Mutex("ExecutionContext"))
    ,   m_resourceContext(new Mutex("Resource"))
    ,   m_cpu{}
{
    /*m_methods = new Method[sections[0].size+sections[0].baseAddress - 0x400000];
    memset(m_methods, 0, sizeof(Method)*(sections[0].size+sections[0].baseAddress - 0x400000));*/
    dsetup::s_dSetupRegistry->registerSymbols(this);
    ddraw::s_dDrawRegistry->registerSymbols(this);
    glide2x::s_glide2xRegistry->registerSymbols(this);
    Event::init();
    strcpy(&getMemory<char>(m_appName->getBlockStart()), appName);
    getMemory<char>(m_env->getBlockStart()) = 0;
    WCHAR* wchar = &getMemory<WCHAR>(m_appNameW->getBlockStart());
    *wchar++ = 0xfffe;
    for (const char* appNameW = appName; *appNameW; ++wchar, ++appNameW)
    {
        *wchar = WCHAR(*appNameW);
    }
    *wchar = 0;
    allocateResourceFixed(new RegistryKey(), HKEY_CLASSES_ROOT);
    allocateResourceFixed(new RegistryKey(), HKEY_CURRENT_USER);
    allocateResourceFixed(new RegistryKey(), HKEY_LOCAL_MACHINE);
    allocateResourceFixed(new RegistryKey(), HKEY_USERS);
    allocateResourceFixed(new RegistryKey(), HKEY_PERFORMANCE_DATA);
    allocateResourceFixed(new RegistryKey(), HKEY_PERFORMANCE_TEXT);
    allocateResourceFixed(new RegistryKey(), HKEY_PERFORMANCE_NLSTEXT);
    allocateResourceFixed(new RegistryKey(), HKEY_CURRENT_CONFIG);
    allocateResourceFixed(new RegistryKey(), HKEY_DYN_DATA);
}

WinApplication::~WinApplication()
{
#ifdef __EMSCRIPTEN__
    Timer::shutdown();
#endif
    delete m_appNameW;
    delete m_appName;
    m_resourceContext->lock();
    for (std::map<x86::reg32, GenericResource*>::const_iterator it = m_resources.begin();
        it != m_resources.end();
        it = m_resources.erase(it))
    {
        it->second->setResourceIndex(0);
        delete it->second;
    }
    m_resourceContext->unlock();
    Event::fini();
    MemMap::fini();
    delete m_resourceContext;
    delete m_executionContext;
    /*delete[] m_methods;*/
    NFS2_ASSERT(SDL_GetAtomicInt(&s_resourceCount) == 0);
}

void WinApplication::addRegistryKey(x86::reg32 root, const char* keyname, const char* valuename, RegistryValue* value)
{
    RegistryKey* key = dynamic_cast<RegistryKey*>(getResource(root));
    NFS2_ASSERT(key);
    const char* subk = keyname;
    while (*subk)
    {
        const char* subkEnd;
        for (subkEnd = subk; *subkEnd && *subkEnd != '\\'; ++subkEnd)
            /* nothing */;
        std::string subkey = std::string(subk, subkEnd);
        RegistryKey* newkey = key->getChild(subkey);
        if (!newkey)
        {
            newkey = new RegistryKey();
            allocateResource(newkey);
            key->addChild(subkey, newkey);
        }
        key = newkey;
        subk = subkEnd;
        if (*subk) subk++;
    }
    allocateResource(value);
    key->addValue(valuename, value);
}

x86::reg32 WinApplication::allocateResourceFixed(GenericResource *resource, x86::reg32 fixedHandle)
{
    NFS2_ASSERT((fixedHandle < 0x20000) || (fixedHandle > 0x20000 + 0x30000));
    m_resourceContext->lock();
    resource->setResourceIndex(fixedHandle);
    bool inserted = m_resources.insert(std::make_pair(fixedHandle, resource)).second;
    NFS2_ASSERT(inserted);
    m_resourceContext->unlock();
    return fixedHandle;
}

x86::reg32 WinApplication::allocateResource(GenericResource *resource)
{
    m_resourceContext->lock();
    x86::reg32 resourceIndex = ++s_resourceIndex + 0x20000;
    resource->setResourceIndex(resourceIndex);
    bool inserted = m_resources.insert(std::make_pair(resourceIndex, resource)).second;
    NFS2_ASSERT(inserted);
    m_resourceContext->unlock();
    return resourceIndex;
}

GenericResource* WinApplication::getResource(x86::reg32 resource)
{
    GenericResource* result = nullptr;
    m_resourceContext->lock();
    std::map<x86::reg32, GenericResource*>::iterator it = m_resources.find(resource);
    if (it != m_resources.end())
    {
        result = it->second;
    }
    else
    {
        result = nullptr;
    }
    m_resourceContext->unlock();
    return result;
}

bool WinApplication::bindLibraryPath(const char* path, const char* translatedLibrary)
{
    auto* library = Library::findLibrary(translatedLibrary);
    x86::reg32 error;
    auto attributes = File::getAttributes(path, error);
    if (!library || attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[modules] Cannot bind path=%s library=%s error=%u", path, translatedLibrary, error);
        return false;
    }
    const auto resolved=File::resolvePath(path);
    m_libraryPaths[resolved] = library;
    std::string filename=path;
    std::replace(filename.begin(),filename.end(),'/','\\');
    if (filename.size()<2 || filename[1]!=':')
        filename="C:" + (filename.empty() || filename[0]!='\\' ? std::string("\\") : std::string()) + filename;
    m_libraryFileNames[resolved]=filename;
    NFS_DIAGNOSTIC(SDL_Log("[modules] Bound verified staged path=%s to translated library=%s", path, translatedLibrary));
    return true;
}

Library* WinApplication::resolveLibrary(const char* name)
{
    if (!name) return nullptr;
    if (!std::strchr(name, '\\') && !std::strchr(name, '/')) return Library::findLibrary(name);
    auto found = m_libraryPaths.find(File::resolvePath(name));
    return found == m_libraryPaths.end() ? nullptr : found->second;
}

std::string WinApplication::libraryPath(const char* name, Library* library)
{
    if (!name || !library) return {};
    const auto resolved=File::resolvePath(name);
    auto found=m_libraryPaths.find(resolved);
    if (found!=m_libraryPaths.end() && found->second==library)
        return m_libraryFileNames.at(resolved);
    // A bare translated name can refer to a verified staged image. Do not
    // guess when the same implementation has several possible image paths.
    std::string result;
    for (const auto& binding:m_libraryPaths)
        if (binding.second==library)
        {
            const auto& filename=m_libraryFileNames.at(binding.first);
            if (!result.empty() && result!=filename) return {};
            result=filename;
        }
    return result;
}

bool WinApplication::moduleFileName(x86::reg32 handle, std::string& path)
{
    if (!handle || handle==1)
    {
        path=getAppNameRaw();
        std::replace(path.begin(),path.end(),'/','\\');
        if (path.size()<2 || path[1]!=':')
            path="C:" + (path.empty() || path[0]!='\\' ? std::string("\\") : std::string()) + path;
        return true;
    }
    auto* module=dynamic_cast<LibraryHandle*>(getResource(handle));
    if (!module || module->path().empty()) return false;
    path=module->path();
    return true;
}

x86::reg32 WinApplication::findLoadedModule(const char* name)
{
    if (!name) return 0;
    std::string requested=name;
    std::replace(requested.begin(),requested.end(),'/','\\');
    const bool bare=requested.find('\\')==std::string::npos && requested.find(':')==std::string::npos;
    x86::reg32 result=0;
    m_resourceContext->lock();
    for (const auto& item:m_resources)
    {
        const auto* module=dynamic_cast<const LibraryHandle*>(item.second);
        if (!module || module->path().empty()) continue;
        const auto& path=module->path();
        const auto compared=bare ? path.substr(path.find_last_of('\\')+1) : path;
        if (!SDL_strcasecmp(compared.c_str(),requested.c_str())) {result=item.first;break;}
    }
    m_resourceContext->unlock();
    return result;
}

x86::reg32 WinApplication::findLibraryHandle(Library* library)
{
    if (!library) return 0;
    x86::reg32 result = 0;
    m_resourceContext->lock();
    for (const auto& item : m_resources)
    {
        auto* handle = dynamic_cast<LibraryHandle*>(item.second);
        if (handle && handle->getLibrary() == library) { result = item.first; break; }
    }
    m_resourceContext->unlock();
    return result;
}

void WinApplication::freeResource(x86::reg32 resource)
{
    if (resource != 0xffffffff)
    {
        m_resourceContext->lock();
        std::map<x86::reg32, GenericResource*>::iterator it = m_resources.find(resource);
        NFS2_ASSERT(it != m_resources.end());
        it->second->setResourceIndex(0);
        delete it->second;
        m_resources.erase(it);
        m_resourceContext->unlock();
    }
}

void WinApplication::registerMethod(x86::reg32 pointer, Method method)
{
    NFS2_ASSERT(m_methods.find(pointer-0x400000) == m_methods.end());
    m_methods[pointer-0x400000] = method;
}

MethodPtr WinApplication::replaceMethod(x86::reg32 pointer, Method method)
{
    auto found=m_methods.find(pointer-0x400000);
    NFS2_ASSERT(found!=m_methods.end() && method.method);
    const MethodPtr previous=found->second.method;
    found->second=method;
    return previous;
}

[[noreturn]] void WinApplication::missingMethod(uint32_t address, const x86::CPU& cpu) const
{
    std::fprintf(stderr, "[guest-call] Unregistered target=0x%08x ip=0x%08x eax=0x%08x ebx=0x%08x ecx=0x%08x edx=0x%08x esi=0x%08x edi=0x%08x esp=0x%08x ebp=0x%08x thread=%llu\n",
        address, cpu.ip, cpu.eax, cpu.ebx, cpu.ecx, cpu.edx, cpu.esi, cpu.edi,
        cpu.esp, cpu.ebp, static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
    std::fflush(stderr);
    std::abort();
}

int WinApplication::runThread(x86::CPU& cpu, x86::reg32 entryPoint, x86::reg32 parameter, bool threadLock)
{
    pauseaudit::ThreadScope observedEntry(entryPoint);
    if (!m_cpu.terminate)
    {
        win32::MemMap threadStorage(4096);
        win32::MemMap threadStack(1024 * 1024);
        cpu.init(threadStorage.getBlockStart(), entryPoint);
        getMemory<x86::reg32>(cpu.efs + 4) = Thread::currentThreadId();
        getMemory<Mutex*>(cpu.efs + 8) = threadLock ? m_executionContext : nullptr;
        LockContext ctx(*this, cpu);
        if (entryPoint == 0x48ed30) webperf::timerEntered();
        cpu.esp = threadStack.getBlockStart() + threadStack.getBlockSize() - 8;
        getMemory<x86::reg32>(cpu.esp + 4) = parameter;
        getMemory<x86::reg32>(cpu.esp) = cpu.ip;
        // Optional per-application guest TLS registration. Retire before FS and
        // stack mappings are freed, including a normal early guest return.
        struct Retirement {
            WinApplication& app; x86::CPU& cpu; ThreadLifecycle callback;
            ~Retirement() { if(callback) callback(app,cpu,false); }
        } retirement{*this,cpu,m_threadLifecycle};
        if(m_threadLifecycle) m_threadLifecycle(*this,cpu,true);
        if(threadLock&&entryPoint==0x48ed30)nativewaitaudit::cpu(this,cpu,entryPoint);
        dynamic_call(entryPoint, cpu);
        return int(cpu.eax);
    }
    else
    {
        return 0;
    }
}

void WinApplication::enableFairExecutionAdmission(SDL_Semaphore* queuedObserver)
{
    m_executionContext->enableFairAdmission(queuedObserver);
}

void WinApplication::lockContext(const x86::CPU& cpu)
{
    Mutex* executionContext = getMemory<Mutex*>(cpu.efs + 8);
    NFS2_ASSERT(executionContext);
    if (executionContext)
    {
        executionContext->lock();
    }
}

void WinApplication::unlockContext(const x86::CPU& cpu)
{
    Mutex* executionContext = getMemory<Mutex*>(cpu.efs + 8);
    NFS2_ASSERT(executionContext);
    if (executionContext)
    {
        if(m_executionRelease)m_executionRelease(*this,cpu);
        executionContext->unlock();
    }
}

void WinApplication::unmarkContext(const x86::CPU& cpu)
{
    Mutex* executionContext = getMemory<Mutex*>(cpu.efs + 8);
    if (executionContext)
    {
        if(m_executionRelease)m_executionRelease(*this,cpu);
        executionContext->unlock();
        getMemory<Mutex*>(cpu.efs + 8) = nullptr;
    }
    else
    {
        NFS2_ASSERT(false);
    }
}

bool WinApplication::executionContextHeld(const x86::CPU& cpu)
{
    if(cpu.efs>0xfffffff0 || !MemMap::containsRange(cpu.efs,16))return false;
    return getMemory<uint32_t>(cpu.efs+4)==Thread::currentThreadId() &&
        getMemory<Mutex*>(cpu.efs+8)==m_executionContext && m_executionContext->heldByCurrentThread();
}

void WinApplication::terminate()
{
    m_cpu.terminate = true;
}

}
