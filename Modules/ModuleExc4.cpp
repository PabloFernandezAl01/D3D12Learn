#include "Globals.h"
#include "ModuleExc4.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ModuleEditor.h"
#include "Utils/ReadData.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Utils/DebugDrawPass.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    constexpr UINT mvpConstantCount = sizeof(Matrix) / sizeof(UINT32);
}

ModuleExc4::ModuleExc4(const D3D12Module* d3d12, const ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers) :
                                                    d3d12(d3d12), resources(resources), shaderDescriptors(shaderDescriptors), samplers(samplers) {}

bool ModuleExc4::init()
{
    if (!d3d12 || !resources || !shaderDescriptors || !samplers)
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

    // 3.- Create VERTEX buffer
    vertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));
    if (!vertexBuffer)
        return false;

    // 4.- Fill Vertex Buffer View
    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    vertexBufferView.SizeInBytes = sizeof(vertices);

    // 5.- Create the texture resource in the DEFAULT heap
    quadTexture = resources->CreateTextureFromFile(L"Assets/Textures/dog.dds");

    // 6.- Create the view descriptor using ModuleShaderDescriptors
    UINT textureHeapSlot = shaderDescriptors->CreateSRV(quadTexture.Get());
    if (textureHeapSlot == UINT_MAX)
        return false;

    texGPUHandler = shaderDescriptors->GetGPUHandle(textureHeapSlot);

    // 7.- Init camera
    camera.LookAt(Vector3(0.f, 3.f, 10.f), Vector3::Zero, Vector3::Up);

    // 8.- Init Debug Draw
    debugDraw = std::make_unique<DebugDrawPass>(device, d3d12->getCommandQueue());

    app->GetModuleEditor()->RegisterWindow("Assignment 1", [this]
    {
         drawEditorPanel();
    });

    return true;
}

void ModuleExc4::drawEditorPanel()
{
    const double averageFPS = app->getFrameStatistics().averageFPS;
    if (averageFPS > 0.0)
        ImGui::Text("Average FPS: %.1f", averageFPS);
    else
        ImGui::TextUnformatted("Average FPS: --");
    ImGui::Separator();

    ImGui::Checkbox("Show Grid", &showGrid);
    ImGui::Checkbox("Show World Axes", &showWorldAxes);

    struct SamplerOption
    {
        ModuleSampler::Type type;
        const char* label;
    };

    constexpr SamplerOption options[] = {
        { ModuleSampler::Type::LinearWrap, "Wrap with Bilinear filtering" },
        { ModuleSampler::Type::LinearClamp, "Clamp with Bilinear filtering" },
        { ModuleSampler::Type::PointWrap, "Wrap with Point filtering" },
        { ModuleSampler::Type::PointClamp, "Clamp with Point filtering" }
    };

    const auto activeOption = std::ranges::find(options, activeSampler, &SamplerOption::type);
    const char* preview = activeOption != std::end(options) ? activeOption->label : "";

    if (ImGui::BeginCombo("Sampler", preview))
    {
        for (const SamplerOption& option : options)
        {
            const bool selected = option.type == activeSampler;
            if (ImGui::Selectable(option.label, selected))
                activeSampler = option.type;
            if (selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}

void ModuleExc4::render()
{
    const float winWidth = float(d3d12->GetBuffersWidth());
    const float winHeight = float(d3d12->GetBuffersHeight());

    // 1.- Set PSO
    commandList->SetPipelineState(pso.Get());

    // 2.- CLEAR THE SCREEN
    float clearColor[] = { 0.f, 0.f, 0.f, 1.f };
    commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);

    // 3.- SET ROOT SIGNATURE
    commandList->SetGraphicsRootSignature(rootSignature.Get());

    // 4.- SET DESCRIPTOR HEAPS (SAMPLERS HEAP AND SRV HEAP)
    ID3D12DescriptorHeap* descriptorHeaps[] = { shaderDescriptors->GetHeap(), samplers->GetHeap()};
    commandList->SetDescriptorHeaps(2, descriptorHeaps);

    // 5.- BIND SRV TABLE
    commandList->SetGraphicsRootDescriptorTable(1, texGPUHandler);

    // 6.- BIND SAMPLERS TABLE
    commandList->SetGraphicsRootDescriptorTable(2, samplers->GetGPUHandle(activeSampler));

    // 7.- ASSIGN THE MVP AS ROOT CONSTANTS

        // 7.1.- VIEW MATRIX
        const Matrix viewMatrix = camera.GetViewMatrix();

        // 7.2.- PROJECTION MATRIX
        const Matrix projectionMatrix = camera.GetProjectionMatrix();

        // 7.3.- TRANSPOSE to ensure column-major memory compatibility with HLSL
        const Matrix mvp = (modelMatrix * viewMatrix * projectionMatrix).Transpose();
        commandList->SetGraphicsRoot32BitConstants(0, mvpConstantCount, &mvp, 0);

    // 8.- SET VERTEX BUFFER
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

    // 9.- VIEWPORT & SCISSOR

        // 9.1.- Set Viewport
        const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, winWidth, winHeight, 0.0f, 1.0f };
        commandList->RSSetViewports(1, &viewport);

        // 9.2.- Set Scissor
        const D3D12_RECT scissor = { 0, 0, static_cast<LONG>(winWidth), static_cast<LONG>(winHeight) };
        commandList->RSSetScissorRects(1, &scissor);

    // 10.- PRIMITIVE TOPOLOGY
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 11.- DRAW CALL
    commandList->DrawInstanced(6, 1, 0, 0);

    // 12.- DEBUG DRAW CALLS
    if (showGrid)
        dd::xzSquareGrid(-10.f, 10.f, 0.f, 1.f, dd::colors::LightGray);

    if (showWorldAxes)
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.f);

    debugDraw->record(commandList, static_cast<uint32_t>(winWidth), static_cast<uint32_t>(winHeight), viewMatrix, projectionMatrix);
}

void ModuleExc4::updateUnscaled(float dt)
{
    camera.update(dt);
}

void ModuleExc4::update(float dt)
{
    // Simple rotation animation to showcase the GameTimer features
    constexpr float rotationDuration = 6.f;
    animationAngle = std::fmod(animationAngle + XM_2PI * (dt / rotationDuration), XM_2PI);
    modelMatrix = Matrix::CreateRotationZ(animationAngle);
}

bool ModuleExc4::createRootSignature()
{
    // 1.- Root parameters
    CD3DX12_ROOT_PARAMETER rootParameters[3]{};

        // 1.1.- MVP MATRIX as Root Constants
        rootParameters[0].InitAsConstants(mvpConstantCount, 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);

        // 1.2.- SRV range
        CD3DX12_DESCRIPTOR_RANGE srvRange{};
        srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0); // 1 SRV at t0, space 0

        // 1.3.- Samplers range
        CD3DX12_DESCRIPTOR_RANGE samplersRange{};
        samplersRange.Init( D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER , 1, 0); // 1 Sampler at s0, space 0

        // 1.4.- Create the tables
        rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
        rootParameters[2].InitAsDescriptorTable(1, &samplersRange, D3D12_SHADER_VISIBILITY_PIXEL);

    // 2.- Root Signature
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(3, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
        return false;

    if (FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
        return false;

    return true;
}

bool ModuleExc4::createPSO()
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    // Assign root signature
    psoDesc.pRootSignature = rootSignature.Get();

    // Read VS and PS
    auto dataVS = DX::ReadData(L"Exercise4VS.cso");
    auto dataPS = DX::ReadData(L"Exercise4PS.cso");

    // Assign them to the PSO
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };

    // Create the input layout descriptor
    D3D12_INPUT_ELEMENT_DESC layout[] = { {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                          {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0} };

    // Assing it to the PSO
    psoDesc.InputLayout = { layout, sizeof(layout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };

    // Some PSO parameters
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

    // Depth Stencil parameters
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    return SUCCEEDED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}
