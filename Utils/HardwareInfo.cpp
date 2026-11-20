#include "Globals.h"
#include "HardwareInfo.h"

#include <iterator>
#include <vector>

void HardwareInfo::collectHardwareInfo(IDXGIAdapter4* adapter, ID3D12Device* device)
{
    *this = {};

    DXGI_ADAPTER_DESC3 adapterDesc{};
    if (SUCCEEDED(adapter->GetDesc3(&adapterDesc)))
    {
        const int length = WideCharToMultiByte(CP_UTF8, 0, adapterDesc.Description,
            -1, nullptr, 0, nullptr, nullptr);
        if (length > 0)
        {
            this->gpuName.resize(length);
            WideCharToMultiByte(CP_UTF8, 0, adapterDesc.Description, -1,
                this->gpuName.data(), length, nullptr, nullptr);
            this->gpuName.pop_back(); // Remove the converted null terminator.
        }

        this->vendorId = adapterDesc.VendorId;
        this->deviceId = adapterDesc.DeviceId;
        this->dedicatedVideoMemory = adapterDesc.DedicatedVideoMemory;
        switch (adapterDesc.VendorId)
        {
            case 0x10DE: this->gpuVendor = "NVIDIA"; break;
            case 0x1002: this->gpuVendor = "AMD"; break;
            case 0x8086: this->gpuVendor = "Intel"; break;
            case 0x1414: this->gpuVendor = "Microsoft"; break;
            case 0x5143: this->gpuVendor = "Qualcomm"; break;
            default: this->gpuVendor = "Unknown"; break;
        }
        this->gpuAvailable = true;
    }

    updateVideoMemoryInfo(adapter);

    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0,
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0
    };
    D3D12_FEATURE_DATA_FEATURE_LEVELS featureLevels{};
    featureLevels.NumFeatureLevels = static_cast<UINT>(std::size(levels));
    featureLevels.pFeatureLevelsRequested = levels;
    if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS,
        &featureLevels, sizeof(featureLevels))))
    {
        this->featureLevel = featureLevels.MaxSupportedFeatureLevel;
        this->featureLevelAvailable = true;
    }

    // Older runtimes reject shader model versions they do not recognize.
    for (int model = D3D_HIGHEST_SHADER_MODEL; model >= D3D_SHADER_MODEL_6_0; --model)
    {
        D3D12_FEATURE_DATA_SHADER_MODEL shaderModel{ static_cast<D3D_SHADER_MODEL>(model) };
        const HRESULT result = device->CheckFeatureSupport(
            D3D12_FEATURE_SHADER_MODEL, &shaderModel, sizeof(shaderModel));
        if (SUCCEEDED(result))
        {
            this->shaderModel = shaderModel.HighestShaderModel;
            this->shaderModelAvailable = true;
            break;
        }
        if (result != E_INVALIDARG)
            break;
    }
    if (!this->shaderModelAvailable)
    {
        D3D12_FEATURE_DATA_SHADER_MODEL shaderModel{ D3D_SHADER_MODEL_5_1 };
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL,
            &shaderModel, sizeof(shaderModel))))
        {
            this->shaderModel = shaderModel.HighestShaderModel;
            this->shaderModelAvailable = true;
        }
    }

    D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
    if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS,
        &options, sizeof(options))))
    {
        this->resourceBindingTier = options.ResourceBindingTier;
        this->resourceBindingTierAvailable = true;
    }

    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory))
    {
        this->totalPhysicalMemory = memory.ullTotalPhys;
        this->availablePhysicalMemory = memory.ullAvailPhys;
        this->systemMemoryAvailable = true;
    }

    DWORD bytes = 0;
    if (!GetLogicalProcessorInformationEx(RelationAll, nullptr, &bytes) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && bytes > 0)
    {
        // Records have variable sizes. Allocate aligned storage and walk by Size.
        std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX> records(
            (bytes + sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX) - 1) /
            sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX));
        if (GetLogicalProcessorInformationEx(RelationAll, records.data(), &bytes))
        {
            const auto* data = reinterpret_cast<const BYTE*>(records.data());
            for (DWORD offset = 0; offset < bytes;)
            {
                const auto* record = reinterpret_cast<
                    const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(data + offset);
                if (record->Size == 0 || record->Size > bytes - offset)
                    break;

                if (record->Relationship == RelationProcessorCore)
                {
                    ++this->physicalCores;
                    for (WORD group = 0; group < record->Processor.GroupCount; ++group)
                    {
                        auto mask = record->Processor.GroupMask[group].Mask;
                        while (mask != 0)
                        {
                            ++this->logicalProcessors;
                            mask &= mask - 1;
                        }
                    }
                }
                else if (record->Relationship == RelationCache)
                {
                    const BYTE level = record->Cache.Level;
                    if (level >= 1 && level <= this->cacheBytes.size())
                        this->cacheBytes[level - 1] += record->Cache.CacheSize;
                }
                offset += record->Size;
            }
            this->cpuAvailable = this->physicalCores > 0;
        }
    }
}

void HardwareInfo::updateVideoMemoryInfo(IDXGIAdapter4* adapter)
{
    videoMemory = {};
    videoMemoryAvailable = adapter && SUCCEEDED(adapter->QueryVideoMemoryInfo(
        0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &videoMemory));
}
