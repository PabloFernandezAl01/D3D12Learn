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

    struct PhongMaterialData
    {
        Vector4 diffuseColour;
        float Kd = 0.8f;
        float Ks = 0.2f;
        float shininess = 32.0f;
        BOOL hasDiffuseTex = FALSE;
    };

    Material();

    bool Load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const std::filesystem::path& modelDirectory, const std::wstring& resourceNamePrefix);

    // This covers 2 cases: 
      // 1.- The material hasn't any associated texture
      // 2.- It has but if failed to load so return false and the shader won't try use it
    inline bool HasTexture() const { return diffuseColorTex != nullptr; }
    const std::string& GetName() const { return name; }
    void SetName(const std::string& value) { name = value; }

    inline D3D12_GPU_DESCRIPTOR_HANDLE GetTextureGPUHandler() const { return texGPUHandler; }

    inline const ModuleSampler::Type& GetActiveSampler() const { return activeSampler; }


    // ----------------------- PHONG GETTERS & SETTERS ------------------------ //
    const PhongMaterialData& GetPhongData() const { return phongData; }

    void SetDiffuseColor(const Vector4& color) { phongData.diffuseColour = color; }

    void SetKd(float kd) { phongData.Kd = kd; }

    void SetKs(float ks) { phongData.Ks = ks; }

    void SetShininess(float shininess) { phongData.shininess = shininess; }
    void SetUseTexture(bool enabled) { phongData.hasDiffuseTex = enabled && HasTexture(); }

    // ----------------------------------------------------------------------- //

private:

    std::string name;
    PhongMaterialData phongData{};

    // Texture
    ComPtr<ID3D12Resource> diffuseColorTex;
    D3D12_GPU_DESCRIPTOR_HANDLE texGPUHandler{};
    ModuleSampler::Type activeSampler = ModuleSampler::Type::LinearWrap;
};
