#pragma once

#include "Module.h"

class D3D12Module;
class ID3D12Resource;

class ModuleResources : public Module
{
public:

    ModuleResources(const D3D12Module* d3d12);

    ComPtr<ID3D12Resource> CreateUploadBuffer(const void* data, size_t bufferSize);
    void CreateDefaultBuffer();

private:

    const D3D12Module* d3d12;

};
