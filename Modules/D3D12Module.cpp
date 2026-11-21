#include "Globals.h"
#include "D3D12Module.h"
#include "dxgidebug.h"
#include "Application.h"

#include <cmath>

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
    D3D12CreateDevice(mAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&mDevice));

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

    // 9.- Swap chain
    if (!createSwapChain())
        return false;

    // 10.- Create Descriptor Heap for the Render Target Views (one for each buffer)
    if (!createRenderTargetViews())
        return false;

    // 11.- Create Descriptor Heap for the Depth Stencil View
    if (!createDepthStencilView())
        return false;

    // 11.- Create Event
    mFenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
      if (!mFenceEvent)
          return false;

    // 12.- Collect the hardware snapshot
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
    return SUCCEEDED((mDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&mCommandQueue))));
}

bool D3D12Module::createCommandAllocators()
{
    for (size_t i = 0; i < backbufferCount; ++i)
    {
        if (FAILED((mDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&mCommandAllocators[i])))))
            return false;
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

    // 2.- Give it a name (don't now what is this for)
    mCommandList->SetName(L"Red boring screen");

    return true;
}

bool D3D12Module::createRenderTargetViews()
{
    // 1.- Create a Heap Descriptor for the RTV
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
    rtvHeapDesc.NumDescriptors = backbufferCount;
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(mDevice->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&mRtvHeap))))
        return false;

    UINT mRtvDescriptorSize = mDevice->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle(mRtvHeap->GetCPUDescriptorHandleForHeapStart());

    // 2.- Create a RTV for each frame.
    for (UINT n = 0; n < backbufferCount; n++)
    {
        if (FAILED(mSwapChain->GetBuffer(n, IID_PPV_ARGS(&mRenderTargets[n]))))
            return false;

        mDevice->CreateRenderTargetView(mRenderTargets[n].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += (1 * mRtvDescriptorSize);
    }

    return true;
}

bool D3D12Module::createDepthStencilView()
{
    // 1.- Create the memory resource for the DSV
    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, mWidth, mHeight,
                                                 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = DXGI_FORMAT_D32_FLOAT;
    clearValue.DepthStencil.Depth = 1.0f;
    clearValue.DepthStencil.Stencil = 0;

    if (!SUCCEEDED(mDevice->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer))))
        return false;

    // Create a Heap Descriptor for the DSV
    D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
    dsvHeapDesc.NumDescriptors = 1;
    dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(mDevice->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&mDsvHeap))))
        return false;

    mDevice->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, mDsvHeap->GetCPUDescriptorHandleForHeapStart());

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
    {
        const UINT64 fenceValue = ++mFrameCounter;
        mCommandQueue->Signal(mFence.Get(), fenceValue);
        waitForFence(fenceValue);
    }

    if (mFenceEvent)
    {
        CloseHandle(mFenceEvent);
        mFenceEvent = nullptr;
    }

	return true;
}

void D3D12Module::resize()
{
    RECT clientRect = {};
    GetClientRect(hWnd, &clientRect);

    uint64_t newWidth = static_cast<uint64_t>(clientRect.right) - clientRect.left;
    uint64_t newHeight = static_cast<uint64_t>(clientRect.bottom) - clientRect.top;

    if (newWidth == 0 || newHeight == 0)
        return;

    if (mWidth == newWidth && mHeight == newHeight)
        return;

    flush();

    // Reset RTVs from old buffers
    for (UINT i = 0; i < backbufferCount; ++i)
    {
        mRenderTargets[i].Reset();
        mFenceValues[i] = 0;
    }

    DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
    ThrowIfFailed(mSwapChain->GetDesc(&swapChainDesc));

    ThrowIfFailed(mSwapChain->ResizeBuffers(
        backbufferCount,
        newWidth,
        newHeight,
        swapChainDesc.BufferDesc.Format,
        swapChainDesc.Flags));

    mWidth = newWidth;
    mHeight = newHeight;

    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();

    if (!createRenderTargetViews())
        return;

    if (!createDepthStencilView())
        return;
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

void D3D12Module::flush()
{
    // Wait for GPU to finish before resizing buffers that might be using
    const UINT64 fenceValue = ++mFrameCounter;
    ThrowIfFailed(mCommandQueue->Signal(mFence.Get(), fenceValue));
    waitForFence(fenceValue);
}

void D3D12Module::waitForFence(UINT64 value)
{
    if (value != 0 && mFence->GetCompletedValue() < value)
    {
        mFence->SetEventOnCompletion(value, mFenceEvent);
        WaitForSingleObject(mFenceEvent, INFINITE);
    }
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

void D3D12Module::render()
{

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
