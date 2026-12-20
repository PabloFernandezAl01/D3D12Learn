#include "Globals.h"
#include "ModuleExc6.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ModuleEditor.h"
#include "Utils/ReadData.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Modules/ModuleRingBuffer.h"
#include "Utils/DebugDrawPass.h"
#include "Models/Model.h"
#include "Models/Mesh.h"
#include "Models/Material.h"

#include <cfloat>
#include <cmath>

namespace
{
    constexpr UINT mvpConstantCount = sizeof(Matrix) / sizeof(UINT32);
    constexpr char duckModelPath[] = "Assets/Models/Duck/Duck.gltf";

    struct PerInstance
    {
        Matrix modelMat;
        Matrix normalMat;
        Material::PhongMaterialData material{};
    };

    struct PerFrame
    {
        Vector3 lightDirection = Vector3::UnitX;
        float pad0{};
        Vector3 lightColour = Vector3::One;
        float pad1{};
        Vector3 ambientColour = Vector3::Zero;
        float pad2{};
        Vector3 cameraPosition = Vector3::Zero;
        float pad3{};
    };

    static_assert(sizeof(PerInstance) == 160);
    static_assert(sizeof(PerFrame) == 64);
}

ModuleExc6::ModuleExc6() = default;

bool ModuleExc6::init()
{
    if (!app)
        return false;

    d3d12 = app->getD3D12();
    resources = app->getResources();
    shaderDescriptors = app->getShaderDescriptors();
    samplers = app->getSamplers();
    ringBuffer = app->getRingBuffer();

    if (!d3d12 || !resources || !shaderDescriptors || !samplers || !ringBuffer)
        return false;

    device = d3d12->getDevice();
    commandList = d3d12->getCommandList();

    if (!device || !commandList)
        return false;

    // 1.- Root signature
    if (!createRootSignature())
        return false;

    // 2.- Pipeline State Object
    if (!createPSO())
        return false;

    // 3.- Load the duck model
    duckModel = std::make_unique<Model>();
    if (!duckModel->Load(duckModelPath))
        return false;

    shaderDescriptors->GetHeap()->SetName(L"Shader Resources Descriptor Heap");
    samplers->GetHeap()->SetName(L"Sampler Descriptor Heap");

    updateModelMatrix();

    // 4.- Init camera
    camera.LookAt(Vector3(0.f, 3.f, 10.f), Vector3::Zero, Vector3::Up);

    // 5.- Init Debug Draw
    debugDraw = std::make_unique<DebugDrawPass>(device, d3d12->getCommandQueue());

    app->GetModuleEditor()->RegisterWindow("Assignment 2", [this]
    {
        drawEditorPanel();
    });

    return true;
}

void ModuleExc6::drawEditorPanel()
{
    const bool geometryOpen = ImGui::CollapsingHeader("Geometry Viewer Options", ImGuiTreeNodeFlags_DefaultOpen);
    if (geometryOpen)
    {

        // ----------------------------------------- FPS ----------------------------------------- //
        const auto& stats = app->getFrameStatistics();
        ImGui::Text("FPS: [%.0f]. Avg. elapsed (Ms): [%.1f]", stats.averageFPS, stats.averageDeltaTime * 1000.0);
        ImGui::Separator();

        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showWorldAxes);
        ImGui::Checkbox("Show gizmo", &showGizmo);
        // ------------------------------------------------------------------------------------- //



        // ------------------------------ MODEL & MESH INFORMATION ------------------------------ //
        const auto& meshes = duckModel->GetMeshes();
        ImGui::TextWrapped("Model loaded: %s (%zu meshes, %zu materials)", duckModelPath, meshes.size(), duckModel->GetMaterials().size());

        for (const auto& mesh : meshes)
        {
            const int vertexCount = mesh->GetNumVertices();
            const int triangleCount = (mesh->HasIndeces() ? mesh->GetNumIndices() : vertexCount) / 3;
            const char* meshName = mesh->GetName().empty() ? "Unnamed mesh" : mesh->GetName().c_str();
            ImGui::TextWrapped("%s: %d vertices, %d triangles", meshName, vertexCount, triangleCount);
        }
        // ------------------------------------------------------------------------------------- //



        // -------------------- IMGUI CODE FOR POSITION, ROTATION, SCALE FIELDS ---------------- //
        ImGui::Separator();
        if (ImGui::RadioButton("Translate", gizmoOperation == ImGuizmo::TRANSLATE))
            gizmoOperation = ImGuizmo::TRANSLATE;
        ImGui::SameLine();
        if (ImGui::RadioButton("Rotate", gizmoOperation == ImGuizmo::ROTATE))
            gizmoOperation = ImGuizmo::ROTATE;
        ImGui::SameLine();
        if (ImGui::RadioButton("Scale", gizmoOperation == ImGuizmo::SCALE))
            gizmoOperation = ImGuizmo::SCALE;
        // ------------------------------------------------------------------------------------- //



        // ----------------------------- TRANSFORM VALUES DRAGGING ----------------------------- //
        bool translationChanged = ImGui::DragFloat3("##Translation", translation.data(), 0.01f);
        ImGui::SameLine();
        if (ImGui::ArrowButton("##ResetTranslation", ImGuiDir_Left))
        {
            translation = {};
            translationChanged = true;
        }
        ImGui::SetItemTooltip("Reset position");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Translation");

        bool rotationChanged = ImGui::DragFloat3("##Rotation", rotationDegrees.data(), 0.5f);
        ImGui::SameLine();
        if (ImGui::ArrowButton("##ResetRotation", ImGuiDir_Left))
        {
            rotationDegrees = {};
            rotationChanged = true;
        }
        ImGui::SetItemTooltip("Reset rotation");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Rotation");

        constexpr float minimumScale = 0.001f;
        bool scaleChanged = ImGui::DragFloat3("##Scale", scale.data(), 0.001f, minimumScale, FLT_MAX, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SameLine();
        if (ImGui::ArrowButton("##ResetScale", ImGuiDir_Left))
        {
            scale = initialScale;
            scaleChanged = true;
        }
        ImGui::SetItemTooltip("Reset scale");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Scale");

        if (translationChanged || rotationChanged || scaleChanged)
            updateModelMatrix();
        // ------------------------------------------------------------------------------------- //
    }


    // ---------------------------------------- LIGHT ----------------------------------------- //
    if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Vector3 direction = lightDirection;
        const ImGuiStyle& style = ImGui::GetStyle();
        const float labelWidth = ImGui::CalcTextSize("Light Direction").x;
        const float normalizeWidth = ImGui::CalcTextSize("Normalize").x + 2.0f * style.FramePadding.x;
        ImGui::SetNextItemWidth(-(labelWidth + normalizeWidth + style.ItemInnerSpacing.x + style.ItemSpacing.x));
        if (ImGui::DragFloat3("Light Direction", &direction.x, 0.01f, -1.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp))
        {
            // A zero direction cannot be normalized by the pixel shader.
            if (direction.LengthSquared() > 1e-8f)
                lightDirection = direction;
        }
        ImGui::SameLine();
        if (ImGui::Button("Normalize"))
            lightDirection.Normalize();

        ImGui::ColorEdit3("Light Colour", &lightColour.x, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_Uint8);
        ImGui::ColorEdit3("Ambient Colour", &ambientColour.x, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_Uint8);
    }
    // ---------------------------------------------------------------------------------------- //



    // -------------------------------------- MATERIAL --------------------------------------- //
    const auto& materials = duckModel->GetMaterials();
    for (size_t materialIndex = 0; materialIndex < materials.size(); ++materialIndex)
    {
        const auto& material = materials[materialIndex];
        const std::string materialLabel = "Material " + (material->GetName().empty() ? std::to_string(materialIndex) : material->GetName());
        ImGui::PushID(static_cast<int>(materialIndex));
        if (ImGui::CollapsingHeader(materialLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto phongData = material->GetPhongData();

            if (ImGui::ColorEdit3("Diffuse Colour", &phongData.diffuseColour.x, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_Uint8))
                material->SetDiffuseColor(phongData.diffuseColour);

            bool useTexture = phongData.hasDiffuseTex != FALSE;
            ImGui::BeginDisabled(!material->HasTexture());
            if (ImGui::Checkbox("Use Texture", &useTexture))
                material->SetUseTexture(useTexture);
            ImGui::EndDisabled();

            if (ImGui::DragFloat("Kd", &phongData.Kd, 0.01f, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp))
                material->SetKd(phongData.Kd);

            if (ImGui::DragFloat("Ks", &phongData.Ks, 0.01f, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp))
                material->SetKs(phongData.Ks);

            if (ImGui::DragFloat("Shininess", &phongData.shininess, 0.5f, 1.0f, 256.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp))
                material->SetShininess(phongData.shininess);
        }
        ImGui::PopID();
    }
    // ---------------------------------------------------------------------------------------- //



    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (!geometryOpen || !showGizmo || viewport->Size.x <= 0.0f || viewport->Size.y <= 0.0f)
        return;

    Matrix matrix = duckModel->GetModelMatrix();
    const Matrix view = camera.GetViewMatrix();
    const Matrix projection = camera.GetProjectionMatrix();
    const Vector3 origin = matrix.Translation();
    const XMVECTOR clipPosition = XMVector4Transform(XMVectorSet(origin.x, origin.y, origin.z, 1.0f), view * projection);

    // The bundled gizmo assumes its origin is past the near plane.
    if (XMVectorGetZ(clipPosition) < 0.001f && !ImGuizmo::IsUsing())
        return;

    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);
    ImGuizmo::Enable(!ImGui::GetIO().KeyAlt);

    if (ImGuizmo::Manipulate(&view._11, &projection._11, gizmoOperation, ImGuizmo::LOCAL, &matrix._11))
    {
        ImGuizmo::DecomposeMatrixToComponents(&matrix._11, translation.data(), rotationDegrees.data(), scale.data());
        duckModel->SetModelMatrix(matrix);
    }
}

void ModuleExc6::render()
{
    BEGIN_EVENT(commandList, "Model Rendering");

    const float winWidth = float(d3d12->GetBuffersWidth());
    const float winHeight = float(d3d12->GetBuffersHeight());

    // 1.- Set PSO
    commandList->SetPipelineState(pso.Get());

    // 2.- CLEAR THE SCREEN
    float clearColor[] = { 0.f, 0.f, 0.f, 1.f };
    commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);

    // 3.- SET ROOT SIGNATURE
    commandList->SetGraphicsRootSignature(rootSignature.Get());

    // 4.- MVP

        // 4.1.- VIEW MATRIX
        const Matrix viewMatrix = camera.GetViewMatrix();

        // 4.2.- PROJECTION MATRIX
        const Matrix projectionMatrix = camera.GetProjectionMatrix();

        // 4.3.- TRANSPOSE to ensure column-major memory compatibility with HLSL
        const Matrix mvp = (duckModel->GetModelMatrix() * viewMatrix * projectionMatrix).Transpose();
        commandList->SetGraphicsRoot32BitConstants(0, mvpConstantCount, &mvp, 0);

    // 5.- CONFIGURE PER FRAME DATA

        PerFrame perFrame{};

        // 5.1 LIGHT
        perFrame.lightColour = lightColour;
        perFrame.lightDirection = lightDirection;

        // 5.1 AMBIENT COLOR
        perFrame.ambientColour = ambientColour;

        // 5.2 CAMERA
        perFrame.cameraPosition = camera.GetPosition();

        // 5.3 ALLOCATE PER FRAME IN BUFFER MEMORY
        auto gpuVirtualAddress = ringBuffer->allocBuffer(&perFrame, sizeof(PerFrame));

        // 5.4 BIND IT TO THE ROOT PARAMETER 2
        commandList->SetGraphicsRootConstantBufferView(2, gpuVirtualAddress);

    // 5.- VIEWPORT & SCISSOR

        // 5.1.- Set Viewport
        const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, winWidth, winHeight, 0.0f, 1.0f };
        commandList->RSSetViewports(1, &viewport);

        // 5.2.- Set Scissor
        const D3D12_RECT scissor = { 0, 0, static_cast<LONG>(winWidth), static_cast<LONG>(winHeight) };
        commandList->RSSetScissorRects(1, &scissor);

    // 6.- PRIMITIVE TOPOLOGY
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 7.- SET DESCRIPTOR HEAPS (SAMPLERS HEAP AND SRV HEAP)
    ID3D12DescriptorHeap* descriptorHeaps[] = { shaderDescriptors->GetHeap(), samplers->GetHeap() };
    commandList->SetDescriptorHeaps(2, descriptorHeaps);



    // ------------------------------ MODEL RENDERING ------------------------------ //

    for (const auto& mesh : duckModel->GetMeshes())
    {
        PerInstance perInstance{};

        // 8.- CONFIGURE THE MATERIAL
        if (mesh->GetMaterialIndex() >= 0)
        {
            // 8.1 GET THE MATERIAL OF THE MESH
            auto& material = duckModel->GetMaterials()[mesh->GetMaterialIndex()];

            // 8.2.- BIND SRV TABLE
            commandList->SetGraphicsRootDescriptorTable(3, material.get()->GetTextureGPUHandler());

            // 8.3.- BIND SAMPLERS TABLE
            commandList->SetGraphicsRootDescriptorTable(4, samplers->GetGPUHandle(material.get()->GetActiveSampler()));

            perInstance.material = material.get()->GetPhongData();
        }

        // 9.- CONFIGURE PER INSTANCE DATA

            // 9.1 NORMAL AND MODEL MATRIX
            const Matrix modelMatrix = duckModel->GetModelMatrix();
            const Matrix normalMatrix = modelMatrix.Invert().Transpose();
            perInstance.modelMat = modelMatrix.Transpose();
            perInstance.normalMat = normalMatrix.Transpose();

            // 9.2 ALLOCATE PER INSTANCE IN BUFFER MEMORY
            auto perInstanceGpuVirtualAddress = ringBuffer->allocBuffer(&perInstance, sizeof(PerInstance));

            // 9.3 BIND IT TO THE ROOT PARAMETER 1
            commandList->SetGraphicsRootConstantBufferView(1, perInstanceGpuVirtualAddress);

        // 10.- SET VERTEX BUFFER
        commandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());

        // 11.- DRAW CALL
        if (mesh->HasIndeces())
        {
            // 11.1.- SET INDEX BUFFER
            commandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
            commandList->DrawIndexedInstanced(mesh->GetNumIndices(), 1, 0, 0, 0);
        }
        else
            commandList->DrawInstanced(mesh->GetNumVertices(), 1, 0, 0);
        
    }

    // ---------------------------------------------------------------------------- //

    END_EVENT(commandList);

    // 12.- DEBUG DRAW CALLS
    if (showGrid)
        dd::xzSquareGrid(-10.f, 10.f, 0.f, 1.f, dd::colors::LightGray);

    if (showWorldAxes)
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.f);

    debugDraw->record(commandList, static_cast<uint32_t>(winWidth), static_cast<uint32_t>(winHeight), viewMatrix, projectionMatrix);
}

void ModuleExc6::update(float dt)
{
    if (showGizmo && ImGuizmo::IsUsing() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
        return;

    rotationDegrees[1] = std::fmod(rotationDegrees[1] + 360.0f * dt / 6.0f, 360.0f);
    updateModelMatrix();
}

void ModuleExc6::updateModelMatrix()
{
    Matrix matrix;
    ImGuizmo::RecomposeMatrixFromComponents(translation.data(), rotationDegrees.data(), scale.data(), &matrix._11);
    duckModel->SetModelMatrix(matrix);
}

void ModuleExc6::updateUnscaled(float dt)
{
    camera.update(dt);
}

bool ModuleExc6::createRootSignature()
{
    // 1.- Root parameters
    const int nParameters = 5;
    CD3DX12_ROOT_PARAMETER rootParameters[nParameters]{};

    CD3DX12_DESCRIPTOR_RANGE srvRange{};
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0);

    CD3DX12_DESCRIPTOR_RANGE samplersRange{};
    samplersRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);

        // 1.1.- MVP MATRIX as Root Constants
        rootParameters[0].InitAsConstants(mvpConstantCount, 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);

        // 1.2.- PerInstance Buffer
        rootParameters[1].InitAsConstantBufferView(1, 0, D3D12_SHADER_VISIBILITY_ALL);

        // 1.3.- PerFrame Buffer
        rootParameters[2].InitAsConstantBufferView(2, 0, D3D12_SHADER_VISIBILITY_ALL);

        // 1.4.- Diffuse texture
        rootParameters[3].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);

        // 1.5.- Texture sampler
        rootParameters[4].InitAsDescriptorTable(1, &samplersRange, D3D12_SHADER_VISIBILITY_PIXEL); 

    // 2.- Root Signature
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(nParameters, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
        return false;

    if (FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
        return false;

    rootSignature->SetName(L"Exercise 6 Root Signature");
    return true;
}

bool ModuleExc6::createPSO()
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    // Assign root signature
    psoDesc.pRootSignature = rootSignature.Get();

    // Read VS and PS
    auto dataVS = DX::ReadData(L"Exercise6VS.cso");
    auto dataPS = DX::ReadData(L"Exercise6PS.cso");

    // Assign them to the PSO
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };

    // Create the input layout descriptor
    D3D12_INPUT_ELEMENT_DESC layout[] = { {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                          {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0},
                                          {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0} };

    // Assing it to the PSO
    psoDesc.InputLayout = { layout, sizeof(layout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };

    // Some PSO parameters
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState.FrontCounterClockwise = TRUE;
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

    // Depth Stencil parameters
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    if (FAILED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso))))
        return false;

    pso->SetName(L"Exercise 6 PSO");
    return true;
}
