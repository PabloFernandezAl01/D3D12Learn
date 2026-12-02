#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "D3D12Module.h"

ModuleShaderDescriptors::ModuleShaderDescriptors(D3D12Module* d3d12) : d3d12(d3d12), mDevice(nullptr), heapIndex(0), handleIncrementSize(0){}

bool ModuleShaderDescriptors::init()
{
    mDevice = d3d12->getDevice();

    if (!mDevice)
        return false;

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = MAX_DESCRIPTORS;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(mDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&mShaderVisibleHeap))))
        return false;

    handleIncrementSize = mDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

bool ModuleShaderDescriptors::cleanUp()
{
    return true;
}

void ModuleShaderDescriptors::Reset()
{
    heapIndex = 0;
}

UINT ModuleShaderDescriptors::CreateSRV(ID3D12Resource* texture)
{
    if (!texture)
        return UINT_MAX;

    const UINT slot = AllocateDescriptor();
    if (slot == UINT_MAX)
        return UINT_MAX;

    // 1.- Calculate the slot handle
    D3D12_CPU_DESCRIPTOR_HANDLE svhCPUHandle = GetCPUHandle(slot);

    // 2.- Create a default shader resource view descriptor
    mDevice->CreateShaderResourceView(texture, nullptr, svhCPUHandle);

    return slot;
}

UINT ModuleShaderDescriptors::AllocateDescriptor()
{
    if (heapIndex >= MAX_DESCRIPTORS)
        return UINT_MAX;

    return heapIndex++;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetCPUHandle(UINT slot) const
{
    D3D12_CPU_DESCRIPTOR_HANDLE svhCPUHandle(mShaderVisibleHeap->GetCPUDescriptorHandleForHeapStart());

    svhCPUHandle.ptr += static_cast<unsigned long long>(slot) * handleIncrementSize;

    return svhCPUHandle;
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetGPUHandle(UINT slot) const
{
    D3D12_GPU_DESCRIPTOR_HANDLE svhGPUHandle(mShaderVisibleHeap->GetGPUDescriptorHandleForHeapStart());

    svhGPUHandle.ptr += static_cast<unsigned long long>(slot) * handleIncrementSize;

    return svhGPUHandle;
}
