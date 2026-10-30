#include "Globals.h"
#include "D3D12Module.h"
#include "dxgidebug.h"

// Helper functions

D3D12Module::D3D12Module(HWND hWnd, uint64_t width, uint64_t height) : mWidth(width), mHeight(height), hWnd(hWnd)
{
    mRtvDescriptorSize = 0;
    mBackBufferIndex = 0;
    mCurrentBuffer = 0;
    mFrameCounter = 0;
    mFenceEvent = 0;

    for (size_t i = 0; i < backbufferCount; ++i)
        mFenceValues[i] = 0;
}

bool D3D12Module::init()
{
    UINT dxgiFactoryFlags = 0;

#if defined(_DEBUG)
    // 1.- Enable the debug layer
    {
        Check(D3D12GetDebugInterface(IID_PPV_ARGS(&mDebugController)));
        mDebugController->EnableDebugLayer();

        dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
    }

    ComPtr<IDXGIInfoQueue> dxgiInfoQueue;
    if (SUCCEEDED(DXGIGetDebugInterface1(0,IID_PPV_ARGS(&dxgiInfoQueue))))
    {
        dxgiInfoQueue->SetBreakOnSeverity(
            DXGI_DEBUG_ALL,
            DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR,
            TRUE
        );

        dxgiInfoQueue->SetBreakOnSeverity(
            DXGI_DEBUG_ALL,
            DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION,
            TRUE
        );
    }
#endif



    // 2.- Create factory
#if defined(_DEBUG)
    CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&mFactory));
#else
    CreateDXGIFactory2(0, IID_PPV_ARGS(&mFactory));
#endif



    // 3.- Gets the adapter from the higher performance hardware
    mFactory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&mAdapter));



    // 4.- Creates the device from de adapter with Feature Level 12
    D3D12CreateDevice(mAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&mDevice));



    // 5.- Create Command Queue
    
        // 5.1.- Descriptor (Basic configuracion for now)
        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;

        // 5.2.- Command Queue
        Check(mDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&mCommandQueue)));



    // 6.- Create Command Allocators
    for (size_t i = 0; i < backbufferCount; ++i)
    {
        Check(mDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&mCommandAllocators[i])));
    }



    // 7.- Create Command List
    Check(mDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, mCommandAllocators[0].Get(), nullptr,IID_PPV_ARGS(&mCommandList)));

        // 7.1.- Close it for now
        Check(mCommandList->Close());

        // 7.2.- Give it a name (don't now what is this for)
        mCommandList->SetName(L"Red boring screen");



    // 8.- Create Fence
    Check(mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mFence)));



    // 9.- Swap chain
    createSwapChain();



    // 10.- Create Descriptor Heap which will contain Render Target View (RTV) descriptors
        
        // 10.1 Descriptor Heap
        {
            // Describe and create a render target view (RTV) descriptor heap.
            D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
            rtvHeapDesc.NumDescriptors = backbufferCount;
            rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            Check(mDevice->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&mRtvHeap)));

            mRtvDescriptorSize = mDevice->GetDescriptorHandleIncrementSize(
                D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        }

        // 10.2 Render Target Views (one for each buffer)
        {
            D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle(mRtvHeap->GetCPUDescriptorHandleForHeapStart());

            // Create a RTV for each frame.
            for (UINT n = 0; n < backbufferCount; n++)
            {
                Check(mSwapChain->GetBuffer(n, IID_PPV_ARGS(&mRenderTargets[n])));
                mDevice->CreateRenderTargetView(mRenderTargets[n].Get(), nullptr, rtvHandle);
                rtvHandle.ptr += (1 * mRtvDescriptorSize);
            }
        }

    // 11.- Create Event
    mFenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
      if (!mFenceEvent)
          return false;

    return true;
}

void D3D12Module::createSwapChain()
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
    Check(mFactory->CreateSwapChainForHwnd(
        mCommandQueue.Get(), // Swap chain needs the queue so that it can force a flush on it.
        hWnd,                // Instance to the windows handle
        &swapChainDesc,
        nullptr,
        nullptr,
        &swapChain1
    ));

    Check(swapChain1.As(&mSwapChain));

    // Store the index that represents the back buffer
    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();
}

bool D3D12Module::cleanUp()
{
    // The GPU can still be using command allocators and swap-chain buffers
    // submitted by the last frame. Wait before their ComPtr members release.
    if (mCommandQueue && mFence && mFenceEvent)
    {
        const UINT64 fenceValue = ++mFrameCounter;
        Check(mCommandQueue->Signal(mFence.Get(), fenceValue));
        waitForFence(fenceValue);
    }

    if (mFenceEvent)
    {
        CloseHandle(mFenceEvent);
        mFenceEvent = nullptr;
    }

	return true;
}

void D3D12Module::waitForFence(UINT64 value)
{
    if (value != 0 && mFence->GetCompletedValue() < value)
    {
        Check(mFence->SetEventOnCompletion(value, mFenceEvent));
        Check(HRESULT_FROM_WIN32(WaitForSingleObject(mFenceEvent, INFINITE) == WAIT_FAILED ? GetLastError() : ERROR_SUCCESS));
    }
}

void D3D12Module::preRender()
{
    mBackBufferIndex = mSwapChain->GetCurrentBackBufferIndex();
    waitForFence(mFenceValues[mBackBufferIndex]);
    Check(mCommandAllocators[mBackBufferIndex]->Reset());
}

void D3D12Module::render()
{
    // Present the frame.
}

void D3D12Module::postRender()
{
    const UINT64 fenceValue = ++mFrameCounter;
    Check(mCommandQueue->Signal(mFence.Get(), fenceValue));
    mFenceValues[mBackBufferIndex] = fenceValue;

    Check(mSwapChain->Present(1, 0));
}
