#include "Globals.h"
#include "Material.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Application.h"

#include <cstddef>

Material::Material() {};

bool Material::Load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material,
    const std::filesystem::path& modelDirectory, const std::wstring& resourceNamePrefix)
{
	const ModuleResources* resources = app ? app->getResources() : nullptr;
	if (!resources)
		return false;

	ModuleShaderDescriptors* shaderDescriptors = app ? app->getShaderDescriptors() : nullptr;
	if (!shaderDescriptors)
		return false;

	// 1.- Store the color (from std::vector<double> to SimpleMath::Vector4)
	data.baseColorFactor = Vector4
	(
		float(material.baseColorFactor[0]), // R
		float(material.baseColorFactor[1]), // G
		float(material.baseColorFactor[2]), // B
		float(material.baseColorFactor[3])  // A
	);

	// 2.- Create a texture resource from the uri in model.images[model.textures[material.baseColorTexture.index]]
	const int textureIndex = material.baseColorTexture.index;
	if (textureIndex != -1)
	{
		// 2.1 Validate the texture index is in a valid range
		if (textureIndex < 0 || static_cast<std::size_t>(textureIndex) >= model.textures.size())
			return false;

		const tinygltf::Texture& texture = model.textures[textureIndex];
		const int imageIndex = texture.source;

		// 2.2 Validate the image index is in a valid range
		if (imageIndex < 0 || static_cast<std::size_t>(imageIndex) >= model.images.size())
			return false;

		const tinygltf::Image& image = model.images[imageIndex];
		if (!image.uri.empty())
		{
			const auto texturePath = modelDirectory / image.uri;
			baseColorTex = resources->CreateTextureFromFile(texturePath.wstring());

			if (baseColorTex)
			{
				baseColorTex->SetName((resourceNamePrefix + L" Base Color Texture - " + texturePath.filename().wstring()).c_str());

				// 2.3 Create the SRV from the texture and store it's GPU handler
				UINT textureHeapSlot = shaderDescriptors->CreateSRV(baseColorTex.Get());
				if (textureHeapSlot == UINT_MAX)
					return false;

				texGPUHandler = shaderDescriptors->GetGPUHandle(textureHeapSlot);
			}
		}
	}

	if (!HasTexture())
	{
		// 2.4 When there is not texture associated with the material, create a null SRV
		UINT textureHeapSlot = shaderDescriptors->CreateNullTexture2DSRV();
		if (textureHeapSlot == UINT_MAX)
			return false;

		texGPUHandler = shaderDescriptors->GetGPUHandle(textureHeapSlot);
	}

	data.hasColourTexture = HasTexture();

	// 3.- Create a 256 bytes size buffer and copy our material data into it
	std::byte uploadData[D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT]{};
	std::memcpy(uploadData, &data, sizeof(data));

	// 4.- Create the constant buffer with our material information
	cBuffer = resources->CreateDefaultBuffer(uploadData, sizeof(uploadData));
	if (!cBuffer)
		return false;

	cBuffer->SetName((resourceNamePrefix + L" Constant Buffer").c_str());
	return true;
}

D3D12_GPU_VIRTUAL_ADDRESS Material::GetCBufferGPUVirtualAddress() const
{
	return cBuffer->GetGPUVirtualAddress();
}
