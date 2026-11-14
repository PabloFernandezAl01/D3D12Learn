#include "Globals.h"
#include "ModuleExc1.h"
#include "Application.h"
#include "D3D12Module.h"

ModuleExc1::ModuleExc1(D3D12Module* d3d12) : d3d12(d3d12), commandList(nullptr) {}

void ModuleExc1::setTransitionColors(const ColorPalette& colors)
{
    transitionColors = colors;
    interpolation = 0.0f;
    currentColorIndex = 0;
    currentColor = transitionColors[0];
}

bool ModuleExc1::init()
{
    commandList = d3d12->getCommandList();
    currentColor = transitionColors[0];

    return true;
}

void ModuleExc1::update(float dt)
{
    // dt llega en microsegundos
    const float deltaSeconds = dt / 1'000'000.0f;

    interpolation += speed * deltaSeconds;

    while (interpolation >= 1.0f)
    {
        interpolation -= 1.0f;
        currentColorIndex = (currentColorIndex + 1) % transitionColorCount;
    }

    const Color& start = transitionColors[currentColorIndex];
    const Color& end = transitionColors[(currentColorIndex + 1) % transitionColorCount];

    currentColor.r = start.r + (end.r - start.r) * interpolation;
    currentColor.g = start.g + (end.g - start.g) * interpolation;
    currentColor.b = start.b + (end.b - start.b) * interpolation;
    currentColor.a = start.a + (end.a - start.a) * interpolation;
}

void ModuleExc1::render()
{
    // Reset command list (created in D3D12 module)
    commandList->Reset(d3d12->getCommandAllocator(), nullptr);

    // This is how filling the original struct looks like:
        // D3D12_RESOURCE_BARRIER renderTargetBarrier;
        // renderTargetBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        // renderTargetBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        // renderTargetBarrier.Transition.pResource = mRenderTargets[mFrameIndex];
        // renderTargetBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        // renderTargetBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        // renderTargetBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    // Create a resource barrier to make the transition of the back buffer from present to render target. Remember we are using a reduced-parameter version.
    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    // Fill the backbuffer with the interpolated color
    float clearColor[] = { currentColor.r, currentColor.g, currentColor.b, currentColor.a };
    commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);

    // // Create a resource barrier to make the transition of the back buffer from render target to present.
    barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();

    // Finally execute commands
    ID3D12CommandList* commandLists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
}
