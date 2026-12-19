#pragma once

#include "Module.h"
#include <dxgi1_6.h>
#include "Utils/HardwareInfo.h"

class D3D12Module : public Module
{
public:


    D3D12Module(HWND hWnd, uint64_t width, uint64_t height);

    bool init() override;
    bool cleanUp() override;

    void preRender() override;
    void postRender() override;

    bool resize();
    bool flush();
    void updateHardwareInfo(double realDeltaTime);

    // Getters
    const HardwareInfo& getHardwareInfo() const { return hardwareInfo; }
    inline ID3D12Device5* getDevice() const { return mDevice.Get(); }
    inline IDXGISwapChain3* getSwapChain() const { return mSwapChain.Get(); }
    static constexpr UINT getBackBufferCount() { return backbufferCount; }
    inline UINT getBackBufferIndex() const { return mBackBufferIndex; }
    inline ID3D12GraphicsCommandList* getCommandList() const { return mCommandList.Get(); }
    inline ID3D12Resource* getBackBuffer() const { return mRenderTargets[mBackBufferIndex].Get(); }
    inline ID3D12CommandQueue* getCommandQueue() const { return mCommandQueue.Get(); }
    inline ID3D12CommandAllocator* getCommandAllocator() const { return mCommandAllocators[mBackBufferIndex].Get(); }

    inline D3D12_CPU_DESCRIPTOR_HANDLE getRenderTargetDescriptor()  const
    {
        return CD3DX12_CPU_DESCRIPTOR_HANDLE(mRtvHeap->GetCPUDescriptorHandleForHeapStart(), mBackBufferIndex, 
            mDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
    }

    inline D3D12_CPU_DESCRIPTOR_HANDLE getDSVDescriptor()  const
    {
        return mDsvHeap->GetCPUDescriptorHandleForHeapStart();
    }

    inline uint64_t GetBuffersWidth() const { return mWidth; }
    inline uint64_t GetBuffersHeight() const { return mHeight; }

private:

    bool configureDebugLayer();
    bool createFactory();
    bool createCommandQueue();
    bool createCommandAllocators();
    bool createCommandList();
    bool createSwapChain();
    bool createDescriptorHeaps();
    bool createRenderTargetViews();
    bool createDepthStencilView();

    bool waitForFence(UINT64 value);

    // Instance to the Window
    HWND hWnd;

    // Static data is collected at initialization and
    // video memory is refreshed periodically.
    HardwareInfo hardwareInfo;
    double hardwareRefreshElapsed = 0.0;
    static constexpr double hardwareRefreshInterval = 0.5;

    static const UINT backbufferCount = 2;

    // Window size
    uint64_t mWidth;
    uint64_t mHeight;

    // Initialization
    ComPtr<IDXGIFactory6> mFactory;
    ComPtr<IDXGIAdapter4> mAdapter;

#if defined(_DEBUG)
    ComPtr<ID3D12Debug1> mDebugController;
    ComPtr<ID3D12DebugDevice> mDebugDevice;
#endif

    ComPtr<ID3D12Device5> mDevice;
    ComPtr<ID3D12CommandQueue> mCommandQueue;
    ComPtr<ID3D12GraphicsCommandList> mCommandList;
    ComPtr<ID3D12CommandAllocator> mCommandAllocators[backbufferCount];

    // Current Frame
    UINT mCurrentBuffer;
    ComPtr<ID3D12DescriptorHeap> mRtvHeap;
    ComPtr<ID3D12Resource> mRenderTargets[backbufferCount];
    ComPtr<IDXGISwapChain3> mSwapChain;
    CD3DX12_RESOURCE_BARRIER renderTargetBarrier{};

    // Depth stencil buffer
    ComPtr<ID3D12DescriptorHeap> mDsvHeap;
    ComPtr<ID3D12Resource> depthStencilBuffer;

    // Fence CPU-GPU sync
    UINT64 mFrameCounter;
    UINT mBackBufferIndex;
    HANDLE mFenceEvent;
    ComPtr<ID3D12Fence> mFence;
    UINT64 mFenceValues[backbufferCount];

};

