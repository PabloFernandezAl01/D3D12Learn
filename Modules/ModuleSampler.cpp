#include "Globals.h"
#include "ModuleSampler.h"
#include "D3D12Module.h"

ModuleSampler::ModuleSampler(D3D12Module* d3d12) : d3d12(d3d12), mDevice(nullptr), samplerDescriptorSize(0) {}

bool ModuleSampler::init()
{
    mDevice = d3d12->getDevice();

    if (!mDevice)
        return false;

    // 1.- Create the samples descriptor heap
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = MAX_SAMPLERS;

    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(mDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplersHeap))))
        return false;

    // 2.- Store descriptor size
    samplerDescriptorSize = mDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    CreateDefaultSamplers();

    return true;
}

bool ModuleSampler::cleanUp()
{
    return true;
}

void ModuleSampler::CreateDefaultSamplers()
{
    const auto createSampler = [this](Type type, D3D12_FILTER filter, D3D12_TEXTURE_ADDRESS_MODE addressMode)
    {
        D3D12_SAMPLER_DESC desc{};
        desc.Filter = filter;
        desc.AddressU = addressMode;
        desc.AddressV = addressMode;
        desc.AddressW = addressMode;
        desc.MaxAnisotropy = 1;
        desc.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        desc.MaxLOD = D3D12_FLOAT32_MAX;
        mDevice->CreateSampler(&desc, GetCPUHandle(static_cast<int>(type)));
    };

    createSampler(Type::LinearWrap, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP); // Wrap with Bilinear filtering
    createSampler(Type::LinearClamp, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP); // Clamp with Bilinear filtering
    createSampler(Type::PointWrap, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP); // Wrap with Point filtering
    createSampler(Type::PointClamp, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP); // Clamp with Point filtering
}
