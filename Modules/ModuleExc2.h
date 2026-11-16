#pragma once

#include "Module.h"
#include <dxgi1_6.h>

class D3D12Module;
class ModuleResources;

class ModuleExc2 : public Module
{
public:

    ModuleExc2(const D3D12Module* d3d12, const ModuleResources* resources);

    bool init() override;
    void render() override;
    bool cleanUp() override;

private:

    bool createRootSignature();
    bool createPSO();

    struct Vertex
    {
        float x, y, z;
    };

    // Already in Clipping space (NO transformations needed)
    Vertex vertices[3] =
    {
         {-1.0f, -1.0f, 0.0f }, // 0
         { 0.0f, 1.0f, 0.0f },  // 1
         { 1.0f, -1.0f, 0.0f }  // 2
    };

    const D3D12Module* d3d12;
    const ModuleResources* resources;

    ID3D12GraphicsCommandList* commandList;
    ID3D12Device5* device;
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};

    D3D12_VIEWPORT viewport{};
    D3D12_RECT scissor{};
};
