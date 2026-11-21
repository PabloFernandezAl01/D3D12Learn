#include "Globals.h"
#include "ModuleExc3.h"
#include "D3D12Module.h"
#include "Utils/ReadData.h"
#include "Modules/ModuleResources.h"

ModuleExc3::ModuleExc3(const D3D12Module* d3d12, const ModuleResources* resources)
    : d3d12(d3d12), resources(resources)
{
}

bool ModuleExc3::init()
{
    if (!d3d12 || !resources)
        return false;

    device = d3d12->getDevice();
    commandList = d3d12->getCommandList();

    if (!device || !commandList)
        return false;;

    // 1.- Root signature
    if (!createRootSignature())
        return false;

    // 2.- Pipeline State Object
    if (!createPSO())
        return false;

    // 3.- Create VERTEX buffer
    vertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));

    // 4.- Fill Vertex Buffer View
    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    vertexBufferView.SizeInBytes = sizeof(vertices);

    return true;
}

void ModuleExc3::render()
{
    // 1.- Set PSO
    commandList->SetPipelineState(pso.Get());

    // 2.- CLEAR THE SCREEN
    float clearColor[] = { 0.f, 0.f, 0.f, 1.f };
    commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);

    // 3.- SET ROOT SIGNATURE
    commandList->SetGraphicsRootSignature(rootSignature.Get());

    // 4.- SET VERTEX BUFFER
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

    // 5.- VIEWPORT & SCISSOR

        // 5.1 - Set Viewport
    float winWidth = float(d3d12->GetBuffersWidth());
    float winHeight = float(d3d12->GetBuffersHeight());
    viewport = { 0.0, 0.0, winWidth, winHeight , 0.0, 1.0 };
    commandList->RSSetViewports(1, &viewport);

    // 5.2.- Set Scissor
    scissor = { 0, 0, long(winWidth), long(winHeight) };
    commandList->RSSetScissorRects(1, &scissor);

    // 6.- PRIMITIVE TOPOLOGY
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 7.- DRAW CALL
    commandList->DrawInstanced(3, 1, 0, 0);
}

bool ModuleExc3::cleanUp()
{
    return true;
}

bool ModuleExc3::createRootSignature()
{
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
        return false;

    if (FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
        return false;

    return true;
}

bool ModuleExc3::createPSO()
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    // Assign root signature
    psoDesc.pRootSignature = rootSignature.Get();

    // Read VS and PS
    auto dataVS = DX::ReadData(L"Exercise2VS.cso");
    auto dataPS = DX::ReadData(L"Exercise2PS.cso");

    // Assign them to the PSO
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };

    // Create the input layout descriptor
    D3D12_INPUT_ELEMENT_DESC layout[] = { {"MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0} };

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

    return SUCCEEDED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

bool ModuleExc3::initMVPMatrix()
{

    mvpMatrix.modelMatrix = SimpleMath::Matrix::Identity;
    mvpMatrix.viewMatrix = SimpleMath::Matrix::Identity;
    mvpMatrix.modelMatrix = SimpleMath::Matrix::Identity;

    return true;
}
