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

    struct PBRPhongMaterialData
    {
        Vector4 diffuseColour;

        Vector3 specularColour{ 0.04f, 0.04f, 0.04f };
        float shininess = 32.0f;

        BOOL hasDiffuseTex = FALSE;
        float padding[3]{};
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
    const PBRPhongMaterialData& GetPBRPhongData() const { return phongData; }

    void SetDiffuseColor(const Vector4& color) { phongData.diffuseColour = color; }

    void SetSpecularColor(const Vector3& color) { phongData.specularColour = color; }

    void SetShininess(float shininess) { phongData.shininess = shininess; }

    void SetUseTexture(bool enabled) { phongData.hasDiffuseTex = enabled && HasTexture(); }

    // ----------------------------------------------------------------------- //

private:

    std::string name;
    PBRPhongMaterialData phongData{};

    // Texture
    ComPtr<ID3D12Resource> diffuseColorTex;
    D3D12_GPU_DESCRIPTOR_HANDLE texGPUHandler{};
    ModuleSampler::Type activeSampler = ModuleSampler::Type::LinearWrap;
};
