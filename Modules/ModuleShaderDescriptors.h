#pragma once

#include "Module.h"

class D3D12Module;

class ModuleShaderDescriptors : public Module
{
public:
    explicit ModuleShaderDescriptors(D3D12Module* d3d12);

    bool init() override;
    bool cleanUp() override;

    void Reset();

    UINT CreateSRV(ID3D12Resource* texture);
    UINT AllocateDescriptor();

    UINT CreateNullTexture2DSRV();

    inline ID3D12DescriptorHeap* GetHeap() { return mShaderVisibleHeap.Get(); }

    inline D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(UINT slot) const
    {
        return CD3DX12_CPU_DESCRIPTOR_HANDLE(mShaderVisibleHeap->GetCPUDescriptorHandleForHeapStart(), static_cast<INT>(slot), handleIncrementSize);
    }

    inline D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT slot) const
    {
        return CD3DX12_GPU_DESCRIPTOR_HANDLE(mShaderVisibleHeap->GetGPUDescriptorHandleForHeapStart(), static_cast<INT>(slot), handleIncrementSize);
    }

private:

    static const UINT MAX_DESCRIPTORS = 64;

    D3D12Module* d3d12;
    ID3D12Device5* mDevice;

    ComPtr<ID3D12DescriptorHeap> mShaderVisibleHeap;
    UINT handleIncrementSize;
    UINT heapIndex;
};
