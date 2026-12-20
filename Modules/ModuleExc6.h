#pragma once

#include "Module.h"
#include "ModuleSampler.h"
#include "Math/SimpleMath.h"
#include "Utils/Camera.h"
#include "ImGuizmo.h"

#include <array>

class D3D12Module;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleRingBuffer;
class DebugDrawPass;
class Model;
class Mesh;

class ModuleExc6 : public Module
{

public:

    ModuleExc6();

    bool init() override;
    void render() override;
    void update(float dt) override;
    void updateUnscaled(float dt) override;

    bool IsGridVisible() const { return showGrid; }
    void SetGridVisible(bool visible) { showGrid = visible; }
    bool AreWorldAxesVisible() const { return showWorldAxes; }
    void SetWorldAxesVisible(bool visible) { showWorldAxes = visible; }

private:

    bool createRootSignature();
    bool createPSO();
    void drawEditorPanel();
    void updateModelMatrix();

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;

    // Debug Draw
    std::unique_ptr<DebugDrawPass> debugDraw;
    bool showGrid = true;
    bool showWorldAxes = true;
    bool showGizmo = true;
    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;

    // Module References
    const D3D12Module* d3d12 = nullptr;
    const ModuleResources* resources = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* samplers = nullptr;
    ModuleRingBuffer* ringBuffer = nullptr;

    // Members from D3D12Module
    ID3D12Device5* device = nullptr;
    ID3D12GraphicsCommandList* commandList = nullptr;

    // Model
    std::unique_ptr<Model> duckModel;

    // Scene
    Vector3 lightDirection = Vector3::UnitX;
    Vector3 lightColour = Vector3::One;
    Vector3 ambientColour{ 0.1f, 0.1f, 0.1f };
    Camera camera{};

    // Transform component
    static constexpr std::array<float, 3> initialScale{0.01f, 0.01f, 0.01f};
    std::array<float, 3> translation{};
    std::array<float, 3> rotationDegrees{};
    std::array<float, 3> scale = initialScale;
};
