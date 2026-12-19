#pragma once

#include "Module.h"

#include "D3D12Module.h"

class ModuleRingBuffer : public Module
{
public:

    explicit ModuleRingBuffer(D3D12Module* d3d12);

    bool init() override;
    bool cleanUp() override;

    void preRender() override;

    D3D12_GPU_VIRTUAL_ADDRESS allocBuffer(const void* data, size_t dataSize);
    void reclaimMemory(size_t sizeToReclaim);

private:

    D3D12Module* d3d12;

    ComPtr<ID3D12Resource> ringBuffer{};
    BYTE* ringBufferPtr{};

    size_t head{};
    size_t tail{};
    size_t totalAllocatedMemory{};
    size_t allocatedMemoryPerBackBuffer[D3D12Module::getBackBufferCount()]{};
};
