#pragma once

#include "Math/SimpleMath.h"
#include "Utils/TinyGltfConfig.h"

#include <filesystem>

class ID3D12Resource;

class Material
{
public:

    Material();

    bool Load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material,
        const std::filesystem::path& modelDirectory);

    inline bool HasTexture() const { return hasTexture; }

private:

    Vector4 baseColorFactor;
    ComPtr<ID3D12Resource> baseColorTex;
    bool hasTexture = true;
};
