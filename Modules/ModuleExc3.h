#pragma once

#include "Module.h"
#include "Math/SimpleMath.h"
#include "Utils/Camera.h"

class D3D12Module;
class ModuleResources;
class DebugDrawPass;

class ModuleExc3 : public Module
{

public:

    ModuleExc3(const D3D12Module* d3d12, const ModuleResources* resources);

    bool init() override;
    void render() override;
    bool cleanUp() override;
    void update(float dt) override;

private:

    struct Vertex
    {
        float x, y, z;
    };

    Vertex vertices[3] =
    {
         {-1.0f, -1.0f, 0.0f }, // 0
         { 0.0f, 1.0f, 0.0f },  // 1
         { 1.0f, -1.0f, 0.0f }  // 2
    };

    struct MVP
    {
        SimpleMath::Matrix modelMatrix;
        SimpleMath::Matrix viewMatrix;
        SimpleMath::Matrix projectionMatrix;
    } mvpMatrix;

    bool createRootSignature();
    bool createPSO();

    // Debug Draw
    std::unique_ptr<DebugDrawPass> debugDraw;

    const D3D12Module* d3d12;
    const ModuleResources* resources;
    ID3D12Device5* device = nullptr;
    ID3D12GraphicsCommandList* commandList = nullptr;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};

    D3D12_VIEWPORT viewport{};
    D3D12_RECT scissor{};

    Camera camera{};
    Matrix modelMatrix{};

    // Triangle Animation
    float animationAngle = 0.f;
};
