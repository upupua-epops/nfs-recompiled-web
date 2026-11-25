#ifndef LIB_WINAPP_H_
#define LIB_WINAPP_H_

#include    <x86.h>
#include    <cpu.h>
#include    <fpu.h>
#include    <lib/memmap.h>
#include    <map>
#include    <string>
#include    <unordered_map>
#include    <SDL3/SDL.h>

namespace win32
{

class WinApplication;
class Mutex;
class RegistryValue;
class Library;

#ifdef NFS_NETIPX17B_VIEW_WATCH
void observeDedicatedViewAccess(const x86::reg8* memory, uint32_t address, const char* file, unsigned line);
#endif

typedef void (*MethodPtr)(WinApplication* application, x86::CPU& cpu);

struct Method
{
    std::string name;
    MethodPtr method;

    void operator()(WinApplication* application, x86::CPU& cpu) const
    {
        method(application, cpu);
    }
};

class GenericResource
{
    friend class WinApplication;
public:
    virtual ~GenericResource();
    x86::reg32 getResourceIndex() const;

protected:
    GenericResource();

    void setResourceIndex(x86::reg32 resourceIndex);

protected:
    x86::reg32  m_resourceIndex;
};

template< typename T >
class Packed
{
public:
    explicit Packed(x86::reg32 value = 0) : m_ptr(value) {}
    operator x86::reg32() const             { return m_ptr; }

private:
    x86::reg32  m_ptr;
};

template< typename T >
struct MemoryAccessor
{
    friend class WinApplication;
private:
    MemoryAccessor(x86::reg8* address) : address(address) {}
    x86::reg8* address;

public:
    MemoryAccessor(const MemoryAccessor& other) = default;
    MemoryAccessor& operator=(const MemoryAccessor& other)
    {
        if (this != &other)
        {
            T value = other;
            memcpy(address, &value, sizeof(T));
        }
        return *this;
    }
    operator T() const { T result; memcpy(&result, address, sizeof(T)); return result; }
    MemoryAccessor& operator=(T value) { memcpy(address, &value, sizeof(T)); return *this; }
    T operator-=(T value) { T result = *this; result -= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator+=(T value) { T result = *this; result += value; memcpy(address, &result, sizeof(T)); return result; }
    T operator|=(T value) { T result = *this; result |= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator&=(T value) { T result = *this; result &= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator^=(T value) { T result = *this; result ^= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator>>=(T value) { T result = *this; result >>= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator<<=(T value) { T result = *this; result <<= value; memcpy(address, &result, sizeof(T)); return result; }
    T operator++(int) { T result = *this; T newValue = result; newValue++; memcpy(address, &newValue, sizeof(T)); return result; }
    T operator--(int) { T result = *this; T newValue = result; newValue--; memcpy(address, &newValue, sizeof(T)); return result; }
    T operator++() { T result = *this; T newValue = result; newValue++; memcpy(address, &newValue, sizeof(T)); return newValue; }
    T operator--() { T result = *this; T newValue = result; newValue--; memcpy(address, &newValue, sizeof(T)); return newValue; }
    T* operator&() { return reinterpret_cast<T*>(address); }
};

template<>
struct MemoryAccessor<x86::IEEEf80>
{
    friend class WinApplication;
private:
    MemoryAccessor(x86::reg8* address) : address(address) {}
    x86::reg8* address;

public:
    MemoryAccessor(const MemoryAccessor& other) = default;
    MemoryAccessor& operator=(const MemoryAccessor& other) = delete;
    operator x86::Float() const { x86::IEEEf80Data result; memcpy(&result, address, sizeof(x86::IEEEf80Data)); return double(x86::IEEEf80(result)); }
    operator x86::IEEEf80() const { x86::IEEEf80Data result; memcpy(&result, address, sizeof(x86::IEEEf80Data)); return x86::IEEEf80(result); }
    MemoryAccessor& operator=(x86::Float value) { x86::IEEEf80 f80value(value); memcpy(address, &f80value.data, sizeof(x86::IEEEf80Data)); return *this; }
    MemoryAccessor& operator=(x86::IEEEf80 value) { memcpy(address, &value.data, sizeof(x86::IEEEf80Data)); return *this; }
};

template<>
struct MemoryAccessor<void>
{
    friend class WinApplication;
private:
    MemoryAccessor(x86::reg8* address) : address(address) {}
    x86::reg8* address;

public:
    MemoryAccessor(const MemoryAccessor& other) = default;
    MemoryAccessor& operator=(const MemoryAccessor& other) = delete;
    void* operator&() { return reinterpret_cast<void*>(address); }
};

template<>
struct MemoryAccessor<const void>
{
    friend class WinApplication;
private:
    MemoryAccessor(x86::reg8* address) : address(address) {}
    x86::reg8* address;

public:
    MemoryAccessor(const MemoryAccessor& other) = default;
    MemoryAccessor& operator=(const MemoryAccessor& other) = delete;
    const void* operator&() { return reinterpret_cast<const void*>(address); }
};

class WinApplication
{
public:
    GenericResource* getResource(x86::reg32 resource);
    void freeResource(x86::reg32 resource);
    x86::reg32 allocateResource(GenericResource* resource);
    x86::reg32 findLibraryHandle(Library* library);
    bool bindLibraryPath(const char* path, const char* translatedLibrary);
    Library* resolveLibrary(const char* name);
    // Path captured from a verified binding, not synthesized for arbitrary handles.
    std::string libraryPath(const char* name, Library* library);
    bool moduleFileName(x86::reg32 handle, std::string& path);
    void enableFairExecutionAdmission(SDL_Semaphore* queuedObserver = nullptr); // before runThread, experimental opt-in
    x86::reg32 findLoadedModule(const char* name);
    x86::reg32 getAppName() const { return m_appName->getBlockStart(); }
    x86::reg32 getAppNameW() const { return m_appNameW->getBlockStart(); }
    x86::reg32 getEnv() const { return m_env->getBlockStart(); }
    char* getAppNameRaw() { return &getMemory<char>(m_appName->getBlockStart()); }
    x86::reg32 processHeapHandle = 0; // Owned by the application's resource table.
    x86::reg32 desktopWindowHandle = 0;
    x86::reg32 primarySoundBuffer = 0; // Non-owning COM index; cleared on final buffer Release.
    x86::reg32 playSoundHandle = 0; // Owns only PlaySound audio, separate from DirectSound.
    x86::reg32 videoModesHandle = 0; // Owned extended THRASH table; cleared on release.
    x86::reg32 fogMenuHandle = 0; // Owned five-choice menu binding, never a native boolean.
    void configureResources(x86::reg32 base, x86::reg32 size, x86::reg32 imageBase)
    { m_resourceSection = {nullptr, base, size}; m_resourceImageBase = imageBase; }
    Section resourceSection() const { return m_resourceSection; }
    x86::reg32 resourceImageBase() const { return m_resourceImageBase; }

    void addRegistryKey(x86::reg32 root, const char* keyname, const char* valuename, RegistryValue* value);

    template< typename T >
#ifdef NFS_NETIPX17B_VIEW_WATCH
    inline MemoryAccessor<T> getMemory(x86::reg32 address, const char* file = __builtin_FILE(),
                                       unsigned line = __builtin_LINE())
    {
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
        if (address >= 0x6fdbe8 && address < 0x6fdc2c)
#else
        if (address >= 0x7cda60 && address <= 0x7cda6b)
#endif
            observeDedicatedViewAccess(m_memory, address, file, line);
        return MemoryAccessor<T>{m_memory + address};
    }
#else
    inline MemoryAccessor<T> getMemory(x86::reg32 address) { return MemoryAccessor<T>{m_memory + address}; }
#endif

    void registerMethod(x86::reg32 pointer, Method method);
    // Install a narrowly scoped adapter before execute(), never during guest execution.
    MethodPtr replaceMethod(x86::reg32 pointer, Method method);
    // Optional read-only diagnostics installed before execute(). Called at the
    // first Glide swap after a mode request, before releasing the guest VM lock.
    using VideoDiagnostic = void (*)(WinApplication&, x86::reg32, x86::reg32);
    void setVideoDiagnostic(VideoDiagnostic diagnostic) { m_videoDiagnostic=diagnostic; }
    void traceVideoMode(x86::reg32 width,x86::reg32 height) {
        if (m_videoDiagnostic) m_videoDiagnostic(*this,width,height);
    }

    int runThread(x86::CPU& cpu, x86::reg32 entryPoint, x86::reg32 parameter = 0, bool threadLock = true);
    using ThreadLifecycle = void (*)(WinApplication&,x86::CPU&,bool);
    void setThreadLifecycle(ThreadLifecycle callback) { m_threadLifecycle=callback; }

    // Opt-in borrowed graphics ownership: release before ANY VM unlock.
    // Host renderer callbacks bracket its setCurrent/clearCurrent interval.
    using ExecutionRelease = void (*)(WinApplication&,const x86::CPU&);
    using GraphicsInterop = void (*)(WinApplication&,bool);
    void setExecutionRelease(ExecutionRelease callback){m_executionRelease=callback;}
    void setGraphicsInterop(GraphicsInterop callback){m_graphicsInterop=callback;}
    void hostGraphicsInterop(bool begin){if(m_graphicsInterop)m_graphicsInterop(*this,begin);}
    void lockContext(const x86::CPU& cpu);
    void unlockContext(const x86::CPU& cpu);
    void unmarkContext(const x86::CPU& cpu);
    bool executionContextHeld(const x86::CPU& cpu);

    void terminate();

public:
    inline void dynamic_call(uint32_t address, x86::CPU& cpu)
    {
        const auto found = m_methods.find(address-0x400000);
        if (found == m_methods.end()) missingMethod(address, cpu);
        const win32::Method& m = found->second;
        //SDL_LogDebug("[%lu] Calling method: %s", SDL_ThreadID(), m.name.c_str());
        m(this, cpu);
    }

protected:
    WinApplication(const char* appName, x86::reg32 baseAddress, const std::vector<Section>& sections);
    ~WinApplication();

    x86::reg32 allocateResourceFixed(GenericResource *resource, x86::reg32 fixedHandle);

private:
    [[noreturn]] void missingMethod(uint32_t address, const x86::CPU& cpu) const;
    VideoDiagnostic                         m_videoDiagnostic = nullptr;
    ThreadLifecycle                         m_threadLifecycle = nullptr;
    ExecutionRelease                        m_executionRelease = nullptr;
    GraphicsInterop                         m_graphicsInterop = nullptr;
    Section                                 m_resourceSection{nullptr, 0, 0};
    std::map<std::string, Library*>           m_libraryPaths;
    std::map<std::string, std::string>        m_libraryFileNames;
    x86::reg32                               m_resourceImageBase = 0x400000;
    x86::reg8*                              m_memory;
    MemMap*                                 m_appName;
    MemMap*                                 m_appNameW;
    MemMap*                                 m_env;
    std::map<x86::reg32, GenericResource*>  m_resources;
    Mutex*                                  m_executionContext;
    Mutex*                                  m_resourceContext;

protected:
    std::unordered_map<x86::reg32, Method>  m_methods;
    x86::CPU                                m_cpu;
};

class LockContext
{
public:
    LockContext(WinApplication& app, const x86::CPU& cpu)
        :   m_application(app)
        ,   m_cpu(cpu)
    {
        m_application.lockContext(cpu);
    }
    ~LockContext()
    {
        m_application.unlockContext(m_cpu);
    }
private:
    WinApplication& m_application;
    const x86::CPU& m_cpu;
};

}

#endif
