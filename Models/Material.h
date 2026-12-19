#pragma once

#include "Math/SimpleMath.h"
#include "Utils/TinyGltfConfig.h"
#include "Modules/ModuleSampler.h"

#include <filesystem>
#include <string>

class ID3D12Resource;

class Material
{
public:

    struct MaterialData
    {
        Vector4 baseColorFactor;
        BOOL hasColourTexture; // use BOOL (4 bytes) instead of C++ bool (1 byte), as HLSL bool is 4 bytes long
    };


    Material();

    bool Load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material,
        const std::filesystem::path& modelDirectory, const std::wstring& resourceNamePrefix);

    // This covers 2 cases: 
    // 1.- The material hasn't any associated texture
    // 2.- It has but if failed to load so return false and the shader won't try use it
    inline bool HasTexture() const { return baseColorTex != nullptr; }

    D3D12_GPU_VIRTUAL_ADDRESS GetCBufferGPUVirtualAddress() const;

    inline D3D12_GPU_DESCRIPTOR_HANDLE GetTextureGPUHandler() const { return texGPUHandler; }

    inline const ModuleSampler::Type& GetActiveSampler() const { return activeSampler; }

private:

    MaterialData data{};

    ComPtr<ID3D12Resource> cBuffer{};

    // Texture
    ComPtr<ID3D12Resource> baseColorTex;
    D3D12_GPU_DESCRIPTOR_HANDLE texGPUHandler{};
    ModuleSampler::Type activeSampler = ModuleSampler::Type::LinearWrap;
};
