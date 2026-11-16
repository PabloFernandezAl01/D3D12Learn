#include "Globals.h"
#include "ModuleExc2.h"
#include "D3D12Module.h"
#include "Utils/ReadData.h"
#include "Modules/ModuleResources.h"

ModuleExc2::ModuleExc2(const D3D12Module* d3d12, const ModuleResources* resources) : d3d12(d3d12), resources(resources), commandList(nullptr), device(nullptr) {};

bool ModuleExc2::init()
{
    // Store the command list from D3D12 module
    commandList = d3d12->getCommandList();
    if (commandList == nullptr)
        return false;

    // Store the device from D3D12 module
    device = d3d12->getDevice();
    if (device == nullptr)
        return false;
    
    // 1.- Root signature
    if (!createRootSignature())
        return false;

    // 2.- Pipeline State Object
    if (!createPSO())
        return false;

    // 3.- Create VERTEX buffer
    vertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));

    // 4.- Fill Vertex Buffer View
    mVertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    mVertexBufferView.StrideInBytes = sizeof(Vertex);
    mVertexBufferView.SizeInBytes = sizeof(vertices);
    
    return true;
}

void ModuleExc2::render()
{
    // Reset command list (created in D3D12 module)
    commandList->Reset(d3d12->getCommandAllocator(), pso.Get());

    // Create a resource barrier to make the transition of the back buffer from present to render target. Remember we are using a reduced-parameter version.
    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);



    // 1.- RENDER TARGETS
    auto rtv = d3d12->getRenderTargetDescriptor();
    commandList->OMSetRenderTargets(1,&rtv, false, nullptr);

    // 2.- CLEAR THE SCREEN
    float clearColor[] = { 0.f, 0.f, 0.f, 1.f };
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);

    // 3.- SET ROOT SIGNATURE
    commandList->SetGraphicsRootSignature(rootSignature.Get());

    // 4.- SET VERTEX BUFFER
    commandList->IASetVertexBuffers(0, 1, &mVertexBufferView);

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



    // Create a resource barrier to make the transition of the back buffer from render target to present.
    barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    // Finally execute commands
    ID3D12CommandList* commandLists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
}

bool ModuleExc2::cleanUp()
{
    return true;
}

bool ModuleExc2::createRootSignature()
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

bool ModuleExc2::createPSO()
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
