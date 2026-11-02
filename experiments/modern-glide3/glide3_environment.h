#pragma once
#include <cstdint>
#include "backend_profile.h"

namespace driver_glide3 {
// Lifecycle and provider-scoped queries. Texture upload and draw remain absent.
// An unprobed backend exposes no usable boards; it says nothing about Safari.
class Environment {
    BackendCatalog m_catalog;
    bool m_initialized=false;
    uint32_t m_callback=0;
    unsigned m_generation=0;
    int32_t m_selected=-1;
    std::optional<bool> m_logoEnabled;
public:
    explicit Environment(BackendCatalog catalog={}):m_catalog(std::move(catalog)) {}
    static constexpr uint32_t NumBoards=0x0f;
    enum class Query { Value, NoSelectedDevice, CapabilityUnavailable, UnknownSelector };
    bool initialized() const { return m_initialized; }
    unsigned generation() const { return m_generation; }
    uint32_t callback() const { return m_callback; }
    int32_t selected() const { return m_selected; }
    uint32_t exposedBoards() const { return m_catalog.count(); }
    const char* backendEvidence() const { return m_catalog.label(); }
    const BackendCatalog& catalog() const {return m_catalog;}
    bool disableLogo() {if(!m_initialized)return false;m_logoEnabled=false;return true;}
    std::optional<bool> logoEnabled() const {return m_logoEnabled;}
    bool attachVerifiedCatalog(BackendCatalog catalog) {
        if(!catalog.contextVerified() || catalog.count()!=m_catalog.count() || !catalog.count())return false;
        m_catalog=std::move(catalog);return true; // lifecycle/selection/callback preserved
    }
    static bool supportsQuery(uint32_t selector) {return selector==NumBoards || selector==4 || selector==0x11 || selector==0x0c || selector==0x0e || selector==0x0a || selector==0x0d || selector==0x13 || selector==0x24;}
    Query query(uint32_t selector,int32_t& value) const {
        if(selector==NumBoards) {value=int32_t(exposedBoards());return Query::Value;}
        if(!supportsQuery(selector)) return Query::UnknownSelector;
        const auto* device=m_initialized?m_catalog.device(m_selected):nullptr;
        if(!device) return Query::NoSelectedDevice;
        if(selector==4) {value=64;return Query::Value;} // implemented virtual fog-table size, not host GPU memory
        if(selector==0x11) {value=device->framebufferChips;return Query::Value;}
        if((selector==0x13 || selector==0x24) && device->textureBytes) {value=selector==0x13?1:16;return Query::Value;}
        if(selector==0x13 || selector==0x24)return Query::CapabilityUnavailable;
        const auto& bytes=selector==0x0c?device->framebufferBytes:selector==0x0a?device->textureSize:selector==0x0d?device->textureBytes:device->unifiedBytes;
        if(!bytes) return Query::CapabilityUnavailable;
        value=*bytes;return Query::Value;
    }
    void initialize() {
        if(!m_initialized) {m_initialized=true;++m_generation;m_selected=exposedBoards()?0:-1;}
    }
    // The callback is a library registration, independent of context lifetime.
    // Preserve it until replacement/NULL; the owning application retires it.
    void shutdown() {m_initialized=false;m_selected=-1;}
    // Validation is explicit: this driver uses a pinned Watcom register callback,
    // not an arbitrary host C function or the generic stdcall wrapper.
    bool setCallback(uint32_t address,bool knownABI) {
        if(address && !knownABI) return false;
        m_callback=address;return true;
    }
    bool select(int32_t device) {
        if(!m_initialized || device<0 || uint32_t(device)>=exposedBoards()) return false;
        m_selected=device;return true;
    }
};
}
