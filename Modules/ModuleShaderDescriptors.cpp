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

UINT ModuleShaderDescriptors::CreateNullTexture2DSRV()
{
    const UINT slot = AllocateDescriptor();
    if (slot == UINT_MAX)
        return UINT_MAX;

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // Standard format
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

    // 1.- Calculate the slot handle
    D3D12_CPU_DESCRIPTOR_HANDLE svhCPUHandle = GetCPUHandle(slot);

    // 2.- Create a default shader resource view descriptor
    mDevice->CreateShaderResourceView(nullptr, &srvDesc, svhCPUHandle);

    return slot;
}
