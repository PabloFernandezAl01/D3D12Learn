#pragma once

#include "Module.h"
#include <array>

class D3D12Module;
struct ID3D12GraphicsCommandList;

class ModuleExc1 : public Module
{
public:

	struct Color {
		float r = 0.f, g = 0.f, b = 0.f, a = 1.f;
	};

	static constexpr size_t transitionColorCount = 10;
	using ColorPalette = std::array<Color, transitionColorCount>;

	ModuleExc1(D3D12Module* d3d12);

	void setTransitionColors(const ColorPalette& colors);

	bool init() override;

	void update(float dt) override;

	void render() override;

private:

	Color currentColor = {};
	ColorPalette transitionColors = {
		Color{ 0.25f, 0.00f, 0.65f, 1.f },
		Color{ 0.85f, 0.00f, 0.55f, 1.f },
		Color{ 1.00f, 0.12f, 0.30f, 1.f },
		Color{ 1.00f, 0.40f, 0.05f, 1.f },
		Color{ 1.00f, 0.85f, 0.05f, 1.f },
		Color{ 0.25f, 1.00f, 0.15f, 1.f },
		Color{ 0.00f, 0.90f, 0.75f, 1.f },
		Color{ 0.00f, 0.45f, 1.00f, 1.f },
		Color{ 0.20f, 0.65f, 1.00f, 1.f },
		Color{ 0.75f, 0.20f, 1.00f, 1.f }
	};
	float interpolation = 0.f;
	size_t currentColorIndex = 0;
	float speed = 0.5f;

	D3D12Module* d3d12;
	ID3D12GraphicsCommandList* commandList;
};

