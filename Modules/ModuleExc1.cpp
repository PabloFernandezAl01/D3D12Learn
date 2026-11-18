#include "Globals.h"
#include "ModuleExc1.h"
#include "Application.h"
#include "D3D12Module.h"

ModuleExc1::ModuleExc1(const D3D12Module* d3d12) : d3d12(d3d12), commandList(nullptr) {}

bool ModuleExc1::init()
{
    commandList = d3d12->getCommandList();

    return true;
}

void ModuleExc1::render()
{
    // Fill the backbuffer with the interpolated color
    float clearColor[] = { 1.f, 0.f, 0.f, 1.f };
    commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);
}
