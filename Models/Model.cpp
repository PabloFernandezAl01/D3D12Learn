#include "Globals.h"
#include "Model.h"
#include "Application.h"
#include "Utils/Logger.h"
#include "Utils/TinyGltfConfig.h"
#include "Mesh.h"
#include "Material.h"

#include <filesystem>

Model::Model() {}
Model::~Model() = default;

bool Model::Load(const std::string& filePath)
{
	Logger& logger = *app->getLogger();
	tinygltf::TinyGLTF gltfContext;
	tinygltf::Model model;

	// 1.- Substract the extension to determine the format
	const std::filesystem::path modelPath(filePath);
	std::wstring ext = modelPath.extension();
	const std::wstring modelName = modelPath.stem().wstring();

	// 2.- Load the gltf file with the correct format
	bool result = true;
	std::string error, warning;

	if (_wcsicmp(ext.c_str(), L".gltf") == 0)
	{
		result = gltfContext.LoadASCIIFromFile(&model, &error, &warning, filePath.c_str());
	}
	else if (_wcsicmp(ext.c_str(), L".glb") == 0)
	{
		result = gltfContext.LoadBinaryFromFile(&model, &error, &warning, filePath.c_str());
	}
	else // Unknown format
	{
		LOG_ERROR(logger, "Unsupported model format for '%s'. Expected .gltf or .glb.", filePath.c_str());
		return false;
	}

	// 3.- Check for warning or errors when loading the file
	if (!error.empty() || !result)
	{
		LOG_ERROR(logger, "Failed to load '%s': %s", filePath.c_str(), error.c_str());
		return false;
	}
	else if (!warning.empty())
		LOG_WARNING(logger, "Loading '%s': %s", filePath.c_str(), warning.c_str());

	// 4.- Fill the model object
	for (const auto& gltfMesh : model.meshes)
	{
		for (const auto& primitive : gltfMesh.primitives)
		{
			// Filter out other primitive modes
			if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
				continue;

			// Meshes without materials are not allowed
			if (primitive.material < 0 || static_cast<std::size_t>(primitive.material) >= model.materials.size())
				return false;

			auto mesh = std::make_unique<Mesh>();
			const std::wstring resourceNamePrefix = modelName + L" Mesh " + std::to_wstring(meshes.size());
			if (!mesh->Load(model, primitive, gltfMesh.name, resourceNamePrefix))
				return false;

			meshes.push_back(std::move(mesh));
		}
	}

	// 5.- Store the information for all the materials associated with this model
	const auto modelDirectory = modelPath.parent_path();
	for (const auto& gltfMaterial : model.materials)
	{
		auto material = std::make_unique<Material>();
		material->SetName(gltfMaterial.name);
		const std::wstring resourceNamePrefix = modelName + L" Material " + std::to_wstring(materials.size());
		if (!material->Load(model, gltfMaterial.pbrMetallicRoughness, modelDirectory, resourceNamePrefix))
			return false;

		materials.push_back(std::move(material));
	}

	return result;
}
