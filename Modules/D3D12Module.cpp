#include "Globals.h"
#include "D3D12Module.h"
#include "dxgidebug.h"
#include "Application.h"

#include <cmath>
#include <string>

D3D12Module::D3D12Module(HWND hWnd, uint64_t width, uint64_t height) : mWidth(width), mHeight(height), hWnd(hWnd)
{
    mBackBufferIndex = 0;
    mCurrentBuffer = 0;
    mFrameCounter = 0;
    mFenceEvent = 0;

    for (size_t i = 0; i < backbufferCount; ++i)
        mFenceValues[i] = 0;
}

bool D3D12Module::init()
{
    // 1.- Enable the debug layer
    if (!configureDebugLayer())
        return false;

    // 2.- Create factory
    if (!createFactory())
        return false;

    // 3.- Gets the adapter from the higher performance hardware
    mFactory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&mAdapter));

    // 4.- Creates the device from de adapter with Feature Level 12
    if (FAILED(D3D12CreateDevice(mAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&mDevice))))
        return false;

    mDevice->SetName(L"D3D12 Device");

    // 5.- Create Command Queue
    if (!createCommandQueue())
        return false;
    
    // 6.- Create Command Allocators
    if (!createCommandAllocators())
        return false;

    // 7.- Create Command List
    if (!createCommandList())
        return false;

    // 8.- Create Fence
    if (FAILED(mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mFence))))
        return false;

    mFence->SetName(L"Frame Fence");

    // 9.- Swap chain
    if (!createSwapChain())
        return false;

    // 10.- Create the RTV and DSV descriptor heaps
    if (!createDescriptorHeaps())
        return false;

    // 11.- Create the render target and depth stencil views
    if (!createRenderTargetViews() || !createDepthStencilView())
        return false;

    // 12.- Create Event
    mFenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
      if (!mFenceEvent)
          return false;

    // 13.- Collect the hardware snapshot
    hardwareInfo.collectHardwareInfo(mAdapter.Get(), mDevice.Get());
    hardwareRefreshElapsed = 0.0;

    return true;
}

bool D3D12Module::configureDebugLayer()
{
#if defined(_DEBUG)
    if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&mDebugController))))
        return false;

    mDebugController->EnableDebugLayer();

    ComPtr<IDXGIInfoQueue> dxgiInfoQueue;
    if (FAILED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiInfoQueue))))
        return false;

    dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, TRUE);
    dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, TRUE);

    return true;
#else
    return true;
#endif
}

bool D3D12Module::createFactory()
{
#if defined(_DEBUG)
    if (FAILED(CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&mFactory))))
        return false;
#else
    if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&mFactory))))
        return false;
#endif

    return true;
}

bool D3D12Module::createCommandQueue()
{
    // 1.- Descriptor (Basic configuracion for now)
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;

    // 2.- Command Queue
    if (FAILED(mDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&mCommandQueue))))
        return false;

    mCommandQueue->SetName(L"Command Queue");
    return true;
}

bool D3D12Module::createCommandAllocators()
{
    for (size_t i = 0; i < backbufferCount; ++i)
    {
        if (FAILED((mDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&mCommandAllocators[i])))))
            return false;

        mCommandAllocators[i]->SetName((L"Command Allocator " + std::to_wstring(i)).c_str());
    }

    return true;
}

bool D3D12Module::createCommandList()
{
    if (FAILED((mDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, mCommandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&mCommandList)))))
        return false;

    // 1.- Close it for now
    if (FAILED((mCommandList->Close())))
        return false;

    mCommandList->SetName(L"Command List");

    return true;
}

bool D3D12Module::createDescriptorHeaps()
{
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = backbufferCount;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(mDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&mRtvHeap))))
        return false;

    mRtvHeap->SetName(L"RTV Descriptor Heap");

    heapDesc.NumDescriptors = 1;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    if (FAILED(mDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&mDsvHeap))))
        return false;

    mDsvHeap->SetName(L"DSV Descriptor Heap");
    return true;
}

bool D3D12Module::createRenderTargetViews()
{
    const UINT rtvDescriptorSize = mDevice->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle(mRtvHeap->GetCPUDescriptorHandleForHeapStart());

    for (UINT n = 0; n < backbufferCount; n++)
    {
        if (FAILED(mSwapChain->GetBuffer(n, IID_PPV_ARGS(&mRenderTargets[n]))))
            return false;

        mRenderTargets[n]->SetName((L"Back Buffer " + std::to_wstring(n)).c_str());
        mDevice->CreateRenderTargetView(mRenderTargets[n].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += rtvDescriptorSize;
    }

    return true;
}

bool D3D12Module::createDepthStencilView()
{
    // 1.- Create the memory resource for the DSV
    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, mWidth, mHeight,
       1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE);

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = DXGI_FORMAT_D32_FLOAT;
    clearValue.DepthStencil.Depth = 1.0f;
    clearValue.DepthStencil.Stencil = 0;

    if (!SUCCEEDED(mDevice->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer))))
        return false;

    depthStencilBuffer->SetName(L"Depth Stencil Buffer");
    mDevice->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, getDSVDescriptor());

    return true;
}

bool D3D12Module::createSwapChain()
{
    // Describe and create the swap chain.
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};

    swapChainDesc.Width = mWidth; // Width of the back buffer in pixels
    swapChainDesc.Height = mHeight; // Height of the back buffer in pixels

    swapChainDesc.BufferCount = backbufferCount; // Double buffering
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // 32-bit RGBA format (8 bits per channel)
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    // This buffer will be used as a render target
    // Modern efficient swap method:
    // - FLIP: Uses page flipping (no copying)
    // - DISCARD: Discard previous back buffer contents
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; 

    swapChainDesc.Stereo = FALSE; // Set to TRUE for stereoscopic 3D rendering (VR/3D Vision)
    swapChainDesc.SampleDesc = { 1, 0 };
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED; // Alpha channel behavior for window blending UNSPECIFIED = Use default behavior

    // Additional swap chain options: 0 = No special flags
    // DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH: Allow full-screen mode switches
    // DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING: Allow tearing in windowed mode (VSync off)
    swapChainDesc.Flags = 0; 
    
    // Creation
    ComPtr<IDXGISwapChain1> swapChain1;
    if (FAILED(mFactory->CreateSwapChainForHwnd(
        mCommandQueue.Get(), // Swap chain needs the queue so that it can force a flush on it.
        hWnd,                // Instance to the windows handle
        &swapChainDesc,
        nullptr,
        nullptr,
        &swapChain1
    )))
    { return false; }

    if (FAILED(swapChain1.As(&mSwapChain)))
        return false;

    // Store the index that represents the back buffer
    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();

    return true;
}

bool D3D12Module::cleanUp()
{
    // The GPU can still be using command allocators and swap-chain buffers
    // submitted by the last frame. Wait before their ComPtr members release.
    if (mCommandQueue && mFence && mFenceEvent)
        flush();

    if (mFenceEvent)
    {
        CloseHandle(mFenceEvent);
        mFenceEvent = nullptr;
    }

	return true;
}

bool D3D12Module::resize()
{
    RECT clientRect = {};
    if (!GetClientRect(hWnd, &clientRect))
        return false;

    const UINT newWidth = static_cast<UINT>(clientRect.right - clientRect.left);
    const UINT newHeight = static_cast<UINT>(clientRect.bottom - clientRect.top);

    if (newWidth == 0 || newHeight == 0)
        return true;

    if (mWidth == newWidth && mHeight == newHeight)
        return true;

    DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
    if (FAILED(mSwapChain->GetDesc(&swapChainDesc)) || !flush())
        return false;

    // Reset RTVs from old buffers
    for (UINT i = 0; i < backbufferCount; ++i)
    {
        mRenderTargets[i].Reset();
        mFenceValues[i] = 0;
    }

    if (FAILED(mSwapChain->ResizeBuffers(
        backbufferCount,
        newWidth,
        newHeight,
        swapChainDesc.BufferDesc.Format,
        swapChainDesc.Flags
    )))
        return false;

    mWidth = newWidth;
    mHeight = newHeight;

    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();

    return createRenderTargetViews() && createDepthStencilView();
}

void D3D12Module::updateHardwareInfo(double realDeltaTime)
{
    hardwareRefreshElapsed += realDeltaTime;

    if (hardwareRefreshElapsed >= hardwareRefreshInterval)
    {
        hardwareInfo.updateVideoMemoryInfo(mAdapter.Get());
        hardwareRefreshElapsed = std::fmod(hardwareRefreshElapsed, hardwareRefreshInterval);
    }
}

bool D3D12Module::flush()
{
    // Wait for the GPU to finish work already submitted to the queue.
    const UINT64 fenceValue = ++mFrameCounter;
    if (FAILED(mCommandQueue->Signal(mFence.Get(), fenceValue)))
        return false;

    return waitForFence(fenceValue);
}

bool D3D12Module::waitForFence(UINT64 value)
{
    if (value != 0 && mFence->GetCompletedValue() < value)
    {
        if (FAILED(mFence->SetEventOnCompletion(value, mFenceEvent)))
            return false;

        return WaitForSingleObject(mFenceEvent, INFINITE) == WAIT_OBJECT_0;
    }

    return true;
}

void D3D12Module::preRender()
{
    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();
    waitForFence(mFenceValues[mBackBufferIndex]);
    mCommandAllocators[mBackBufferIndex]->Reset();

    // Reset command list (created in D3D12 module)
    mCommandList->Reset(getCommandAllocator(), nullptr);

    // Create a resource barrier to make the transition of the back buffer from present to render target. Remember we are using a reduced-parameter version.
    renderTargetBarrier = CD3DX12_RESOURCE_BARRIER::Transition(getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    mCommandList->ResourceBarrier(1, &renderTargetBarrier);

    auto rtv = getRenderTargetDescriptor();
    const auto dsv = getDSVDescriptor();

    mCommandList->OMSetRenderTargets(1, &rtv, false, &dsv);
    mCommandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.f, 0, 0, nullptr);
}

void D3D12Module::postRender()
{
    // Create a resource barrier to make the transition of the back buffer from render target to present.
    renderTargetBarrier = CD3DX12_RESOURCE_BARRIER::Transition(getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    mCommandList->ResourceBarrier(1, &renderTargetBarrier);

    mCommandList->Close();

    // Finally execute commands
    ID3D12CommandList* commandLists[] = { mCommandList.Get()};
    mCommandQueue->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

    // Present the frame
    mSwapChain->Present(1, 0);

    const UINT64 fenceValue = ++mFrameCounter;
    mCommandQueue->Signal(mFence.Get(), fenceValue);
    mFenceValues[mBackBufferIndex] = fenceValue;
}
