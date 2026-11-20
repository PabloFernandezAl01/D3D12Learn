#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <array>
#include <string>

class HardwareInfo
{
public:
    // Takes a snapshot. The adapter and device must be valid and are not retained.
    void collectHardwareInfo(IDXGIAdapter4* adapter, ID3D12Device* device);
    void updateVideoMemoryInfo(IDXGIAdapter4* adapter);

    std::string gpuName;
    std::string gpuVendor;
    UINT vendorId = 0;
    UINT deviceId = 0;
    UINT64 dedicatedVideoMemory = 0;
    bool gpuAvailable = false;

    DXGI_QUERY_VIDEO_MEMORY_INFO videoMemory{};
    bool videoMemoryAvailable = false;

    D3D_FEATURE_LEVEL featureLevel{};
    D3D_SHADER_MODEL shaderModel{};
    D3D12_RESOURCE_BINDING_TIER resourceBindingTier{};
    bool featureLevelAvailable = false;
    bool shaderModelAvailable = false;
    bool resourceBindingTierAvailable = false;

    UINT64 totalPhysicalMemory = 0;
    UINT64 availablePhysicalMemory = 0;
    bool systemMemoryAvailable = false;

    UINT physicalCores = 0;
    UINT logicalProcessors = 0;
    // Total reported cache capacity per level, including instruction/data caches.
    std::array<UINT64, 3> cacheBytes{};
    bool cpuAvailable = false;
};
