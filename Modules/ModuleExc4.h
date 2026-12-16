#pragma once

#include "Module.h"
#include "ModuleSampler.h"
#include "Math/SimpleMath.h"
#include "Utils/Camera.h"

class D3D12Module;
class ModuleResources;
class ModuleShaderDescriptors;
class DebugDrawPass;

class ModuleExc4 : public Module
{

public:

    ModuleExc4(const D3D12Module* d3d12, const ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers);

    bool init() override;
    void render() override;
    void update(float dt) override;
    void updateUnscaled(float dt) override;

    bool IsGridVisible() const { return showGrid; }
    void SetGridVisible(bool visible) { showGrid = visible; }
    bool AreWorldAxesVisible() const { return showWorldAxes; }
    void SetWorldAxesVisible(bool visible) { showWorldAxes = visible; }
    ModuleSampler::Type GetActiveSampler() const { return activeSampler; }
    void SetActiveSampler(ModuleSampler::Type type) { activeSampler = type; }

private:


    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };

    Vertex vertices[6] =
    {
         { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
         { Vector3(-1.0f, 1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
         { Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
         { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
         { Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
         { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f, 1.2f) }
    };

    bool createRootSignature();
    bool createPSO();
    void drawEditorPanel();

    // Debug Draw
    std::unique_ptr<DebugDrawPass> debugDraw;
    bool showGrid = true;
    bool showWorldAxes = true;

    // Members from D3D12Module
    const D3D12Module* d3d12;
    const ModuleResources* resources;
    ModuleShaderDescriptors* shaderDescriptors;
    ModuleSampler* samplers;
    ID3D12Device5* device = nullptr;
    ID3D12GraphicsCommandList* commandList = nullptr;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;

    // Vertex Buffer
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};

    // Texture
    ComPtr<ID3D12Resource> quadTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE texGPUHandler{};
    ModuleSampler::Type activeSampler = ModuleSampler::Type::LinearWrap;

    Camera camera{};
    Matrix modelMatrix{};

    // Quad rotation
    float animationAngle = 0.f;
};
