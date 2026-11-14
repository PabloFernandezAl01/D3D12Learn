#pragma once

#include "Module.h"
#include <array>

class D3D12Module;
struct ID3D12GraphicsCommandList;

class ModuleExc1 : public Module
{
public:

	ModuleExc1(const D3D12Module* d3d12);

	bool init() override;

	void render() override;

private:

	const D3D12Module* d3d12;
	ID3D12GraphicsCommandList* commandList;
};

