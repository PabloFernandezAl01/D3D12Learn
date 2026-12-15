#include "Globals.h"
#include "Material.h"
#include "Modules/ModuleResources.h"
#include "Application.h"

#include <cstddef>

Material::Material() {};

bool Material::Load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material,
    const std::filesystem::path& modelDirectory)
{
	const ModuleResources* resources = app ? app->getResources() : nullptr;
	if (!resources)
		return false;

	// 1.- Store the color (from std::vector<double> to SimpleMath::Vector4)
	baseColorFactor = Vector4
	(
		float(material.baseColorFactor[0]), // R
		float(material.baseColorFactor[1]), // G
		float(material.baseColorFactor[2]), // B
		float(material.baseColorFactor[3])  // A
	);

	// 2.- Create a texture resource from the uri in model.images[model.textures[material.baseColorTexture.index]]
	const int textureIndex = material.baseColorTexture.index;
	hasTexture = textureIndex != -1;

	if (hasTexture)
	{
		// 2.1 Validate the texture index is in a valid range
		if (textureIndex < 0 || static_cast<std::size_t>(textureIndex) >= model.textures.size())
			return false;

		const tinygltf::Texture& texture = model.textures[textureIndex];
		const int imageIndex = texture.source;

		// 2.2 Valid the image index is in a valid range
		if (imageIndex < 0 || static_cast<std::size_t>(imageIndex) >= model.images.size())
			return false;

		const tinygltf::Image& image = model.images[imageIndex];
		if (!image.uri.empty())
		{
			const auto texturePath = modelDirectory / image.uri;
			baseColorTex = resources->CreateTextureFromFile(texturePath.wstring());

			if (!baseColorTex)
				return false;
		}
	}

	return true;
}
