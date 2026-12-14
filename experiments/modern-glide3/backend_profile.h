#pragma once
#include <cstdint>
#include <optional>
#include <vector>
#include <utility>
#include "webgl_device.h"
#include "texture_arena.h"

namespace driver_glide3 {
struct BackendIdentity {
    static constexpr const char* profile="nfs-webgl2-experimental-v1";
    static constexpr const char* interfaceRevision="3.00";
    static constexpr const char* backendVersion="0.2";
    // Virtual interface identity, never a host GPU string or a Voodoo model.
    static constexpr const char* strings[]={"", "NFS WebGL2", "NFS Glide3 WebGL2 (experimental)",
        "NFS Web Port", "3.00 experimental subset; NFS backend 0.2", "ERROR"};
    static unsigned stringIndex(uint32_t selector) {return selector>=0xa0 && selector<=0xa4?selector-0xa0:5;}
};

struct DeviceCapabilities {
    // GR_NUM_FB counts framebuffer chips, not color buffers/resolutions.
    int32_t framebufferChips=1;
    std::optional<int32_t> framebufferBytes;
    std::optional<int32_t> unifiedBytes;
    std::optional<int32_t> textureBytes;
    std::optional<int32_t> textureSize;
    DeviceCapabilities(int32_t chips=1,std::optional<int32_t> fb={},std::optional<int32_t> uma={},std::optional<int32_t> tex={},std::optional<int32_t> size={}):framebufferChips(chips),framebufferBytes(fb),unifiedBytes(uma),textureBytes(tex),textureSize(size) {}
};

class BackendCatalog {
public:
    enum class Evidence { HarnessNoContext, ControlledTestProvider, VerifiedWebGL, VerifiedDiscovery };
private:
    Evidence m_evidence=Evidence::HarnessNoContext;
    std::vector<DeviceCapabilities> m_devices;
    const WebGLDevice* m_realDevice=nullptr;
    ModeMask m_availableModes=0;
public:
    BackendCatalog()=default;
    // Test data can never be promoted to VerifiedWebGL or an operational backend.
    static std::optional<BackendCatalog> controlled(std::vector<DeviceCapabilities> devices) {
        if(devices.size()>16) return std::nullopt;
        for(const auto& device:devices)
            if(device.framebufferChips<1 || device.framebufferChips>2 ||
               (device.framebufferBytes && *device.framebufferBytes<0) ||
               (device.unifiedBytes && *device.unifiedBytes<0)) return std::nullopt;
        BackendCatalog result;result.m_evidence=Evidence::ControlledTestProvider;
        result.m_devices=std::move(devices);return result;
    }
    static std::optional<BackendCatalog> measured(const WebGLDevice& device,uint32_t textureBudget) {
        if(!device.verified() || !TextureArena(textureBudget).valid())return {};
        BackendCatalog result;result.m_evidence=Evidence::VerifiedWebGL;result.m_realDevice=&device;
        // Backend budgets, NOT measured VRAM. Only the resource-address and
        // framebuffer contracts are implemented; operational() remains false.
        result.m_availableModes=device.availableModes();
        result.m_devices.push_back({1,int32_t(framebufferBudget(result.m_availableModes)),0,int32_t(textureBudget),
                                    std::min(device.maxTexture, TextureArena::MaxEdge)});return result;
    }
    // Owned snapshot of actual scratch-context/FBO measurements. This supports
    // pre-window Glide discovery, NOT a claim of a live game context. Never keep
    // a dangling pointer to the retired measurement device.
    static std::optional<BackendCatalog> discovery(const WebGLDevice& device,uint32_t budget) {
        auto result=measured(device,budget);if(!result)return {};
        result->m_evidence=Evidence::VerifiedDiscovery;result->m_realDevice=nullptr;return result;
    }
    Evidence evidence() const {return m_evidence;}
    ModeMask availableModes() const {return resourceProfileVerified()?m_availableModes:0;}
    bool operational() const {return false;}
    bool contextVerified() const {return m_evidence==Evidence::VerifiedWebGL && m_realDevice && m_realDevice->verified();}
    bool resourceProfileVerified() const {return contextVerified() || m_evidence==Evidence::VerifiedDiscovery;}
    const char* label() const {
        switch(m_evidence) {
        case Evidence::HarnessNoContext:return "no-context/not-probed";
        case Evidence::ControlledTestProvider:return "controlled-test-provider";
        case Evidence::VerifiedWebGL:return "verified-webgl-provider";
        case Evidence::VerifiedDiscovery:return "verified-discovery/SDL-context-pending";
        }
        return "invalid-provider";
    }
    uint32_t count() const {return m_evidence==Evidence::VerifiedWebGL && !contextVerified()?0:uint32_t(m_devices.size());}
    const DeviceCapabilities* device(int32_t index) const {
        if(m_evidence==Evidence::VerifiedWebGL && !contextVerified())return nullptr;
        return index>=0 && uint32_t(index)<count()?&m_devices[std::size_t(index)]:nullptr;
    }
};
}
