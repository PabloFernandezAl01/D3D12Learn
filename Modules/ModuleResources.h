#pragma once

#include "Module.h"
#include <dxgi1_6.h>
#include <string>

class D3D12Module;
class ID3D12Resource;

class ModuleResources : public Module
{
public:

    ModuleResources(D3D12Module* d3d12);

    bool init() override;
    bool cleanUp() override;

    ComPtr<ID3D12Resource> CreateUploadBuffer(const void* data, size_t bufferSize, const std::wstring& resourceName = L"Upload Buffer") const;
    ComPtr<ID3D12Resource> CreateDefaultBuffer(const void* data, size_t bufferSize, const std::wstring& resourceName = L"Default Buffer") const;
    ComPtr<ID3D12Resource> CreateTextureFromFile(const std::wstring& filePath, const std::wstring& resourceName = L"Texture") const;

private:

    D3D12Module* d3d12;

    ComPtr<ID3D12GraphicsCommandList> mCommandList;
    ComPtr<ID3D12CommandAllocator> mCommandAllocator;

};
