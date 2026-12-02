#pragma once

#include "Module.h"

class D3D12Module;

class ModuleSampler : public Module
{
public:

    ModuleSampler(D3D12Module* d3d12);

    bool init() override;
    bool cleanUp() override;

    inline ID3D12DescriptorHeap* GetHeap() { return samplersHeap.Get(); }

    inline D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(int index) 
    {
        return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplersHeap->GetCPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
    }

    inline D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(int index)
    {
        return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplersHeap->GetGPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
    }

private:

    static const UINT MAX_SAMPLERS = 8;

    void CreateDefaultSamplers();

    D3D12Module* d3d12;
    ID3D12Device5* mDevice;

    ComPtr<ID3D12DescriptorHeap> samplersHeap;
    UINT samplerDescriptorSize;
};
