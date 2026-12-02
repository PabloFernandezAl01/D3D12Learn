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

    // 3.-
    CreateDefaultSamplers();

    return true;
}

bool ModuleSampler::cleanUp()
{
    return true;
}

void ModuleSampler::CreateDefaultSamplers()
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplersHeap->GetCPUDescriptorHandleForHeapStart();

    // 1.- Create an array with all the default samples
    D3D12_SAMPLER_DESC samplers[] = {
        {
            // 1. Linear wrap
            D3D12_FILTER_MIN_MAG_MIP_LINEAR ,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP , D3D12_TEXTURE_ADDRESS_MODE_WRAP , D3D12_TEXTURE_ADDRESS_MODE_WRAP ,
            0.0f, // MipLODBias
            1, // MaxAnisotropy
            D3D12_COMPARISON_FUNC_ALWAYS , // ignored for non-comparison filters
            { 0, 0, 0, 0 }, // BorderColor (unused)
            0.0f, D3D12_FLOAT32_MAX // MinLOD, MaxLOD
        },
        {
            // 2. Point clamp
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, // MipLODBias
            1, // MaxAnisotropy
            D3D12_COMPARISON_FUNC_ALWAYS , // ignored for non-comparison filters
            { 0, 0, 0, 0 }, // BorderColor (unused)
            0.0f, D3D12_FLOAT32_MAX // MinLOD, MaxLOD
        }
    };

    // 2.- Add them to the heap contiguously
    for (size_t i = 0; i < std::size(samplers); ++i)
    {
        mDevice->CreateSampler(&samplers[i], cpuHandle);
        cpuHandle.ptr += samplerDescriptorSize; // Next slot
    }
}
