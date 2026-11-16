#pragma once

#include "Module.h"

class D3D12Module;
struct ID3D12GraphicsCommandList;

class ModuleExc2 : public Module
{
public:

    ModuleExc2(const D3D12Module* d3d12);

    bool init() override;
    void render() override;
    bool cleanUp() override;

private:

    const D3D12Module* d3d12;
    ID3D12GraphicsCommandList* commandList;
};
