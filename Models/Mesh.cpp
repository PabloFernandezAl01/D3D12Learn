#include "Globals.h"
#include "Mesh.h"
#include "Utils/TinyGltfConfig.h"

#include <cstddef>
#include <cstdint>

namespace
{
    bool loadAccessorData(std::uint8_t* data, std::size_t elemSize, std::size_t stride,
        std::size_t elemCount, const tinygltf::Model& model, int accessorIndex)
    {
        // Not valid accessor index
        if (accessorIndex < 0)
            return false;

        const auto& accessor = model.accessors[accessorIndex];

        const int componentSize = tinygltf::GetComponentSizeInBytes(accessor.componentType);
        const int componentCount = tinygltf::GetNumComponentsInType(accessor.type);

        if (componentSize <= 0 || componentCount <= 0)
            return false;

        // The expected size of our element does not match the size of the element in gltf
        if (elemSize != static_cast<std::size_t>(componentSize * componentCount))
            return false;

        // Not valid buffer view index
        if (accessor.bufferView < 0)
            return false;

        model.bufferViews[accessor.bufferView].buffer;

        return false;
    }

    bool loadAccessorData(std::uint8_t* data, std::size_t elemSize, std::size_t stride,
        std::size_t elemCount, const tinygltf::Model& model,
        const std::map<std::string, int>& attributes, const char* accessorName)
    {
        auto it = attributes.find(accessorName);
        if (it != attributes.end())
        {
            return loadAccessorData(data, elemSize, stride, elemCount, model, it->second);
        }

        return false;
    }
}

Mesh::Mesh() {}

bool Mesh::Load(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
    // 1.- Get the iterator for the Vertex attributes
    auto itPos = primitive.attributes.find("POSITION");
    if (itPos == primitive.attributes.end()) 
        return false; // No position, no geometry data

    if (itPos->second < 0)
        return false;

    // 2.- Now get the Vertex Attributes from the accessor
    auto numVertices = uint32_t(model.accessors[itPos->second].count);

    // Funny way of avoiding doing malloc (haha)
    std::vector<Vertex> vertices(numVertices);
    uint8_t* vertexData = (uint8_t*)vertices.data();

    // 3.- Load the position information in vertexData.position
    bool ok = loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex), numVertices, model, itPos->second);

    // 4.- Try to load the uv coords in vertexData.texCoord0


    return true;
}
