#include "Globals.h"
#include "Mesh.h"
#include "Utils/TinyGltfConfig.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace
{
    bool loadAccessorData(std::uint8_t* data, std::size_t elemSize, std::size_t stride,
        std::size_t elemCount, const tinygltf::Model& model, int accessorIndex)
    {
        // 1.- Check if it's a valid accessor index
        if (accessorIndex < 0 || static_cast<std::size_t>(accessorIndex) >= model.accessors.size())
            return false;

        const auto& accessor = model.accessors[accessorIndex];

        // 2.- Sparse accessors not supported for now
        if (accessor.sparse.isSparse)
            return false;

        // 3.- Check if the expected elements match with the elements of the accessor
        if (elemCount != accessor.count)
            return false;

        const int componentSize = tinygltf::GetComponentSizeInBytes(accessor.componentType);
        const int componentCount = tinygltf::GetNumComponentsInType(accessor.type);

        if (componentSize <= 0 || componentCount <= 0)
            return false;

        // 4.- Check if the expected size of our element match the size of the element in gltf
        if (elemSize != static_cast<std::size_t>(componentSize * componentCount))
            return false;

        // 5.- Check if the buffer view index is valid
        if (accessor.bufferView < 0 || static_cast<std::size_t>(accessor.bufferView) >= model.bufferViews.size())
            return false;

        // 6.- Obtain Accessor -> BufferView -> Buffer
        const auto& bufferView = model.bufferViews[accessor.bufferView];

        // 7.- Check if the buffer index is valid
        if (bufferView.buffer < 0 || static_cast<std::size_t>(bufferView.buffer) >= model.buffers.size())
            return false;

        const auto& buffer = model.buffers[bufferView.buffer];

        // 8.- Check that the stride is valid
            // 8.1 First by checking that is positive
            // 8.2 Second by checking that is greater than an element size (the opposite would not make sense)
        const int byteStride = accessor.ByteStride(bufferView);
        if (byteStride <= 0 || static_cast<std::size_t>(byteStride) < elemSize)
            return false;

        const auto sourceStride = static_cast<std::size_t>(byteStride);

        // 9.- Check that the view fits in the buffer
            // 9.1 First by checking that the offset is not larget than the buffer size
            // 9.2 Then check that the view fits in the bytes remaining after the offset
        if (bufferView.byteOffset > buffer.data.size() || bufferView.byteLength > buffer.data.size() - bufferView.byteOffset)
            return false;

        // 10.- Check that every element fits in the view
        if (elemCount == 0 || accessor.byteOffset > bufferView.byteLength)
            return false;

        // 11.- Reserve room for the last element, then check how many strides fit before it.
        const std::size_t availableBytes = bufferView.byteLength - accessor.byteOffset;
        if (elemSize > availableBytes || elemCount - 1 > (availableBytes - elemSize) / sourceStride)
            return false;

        const auto* source = buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;

        // 12.- Finally, copy each element from the gltf buffer to our data buffer offsetting by strides
        for (size_t i = 0; i < elemCount; ++i)
        {
            std::memcpy(data + stride * i, source + sourceStride * i, elemSize);
        }

        return true;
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

    // 2.- Check if it's a valid accessor index
    if (itPos->second < 0 || static_cast<std::size_t>(itPos->second) >= model.accessors.size())
        return false;

    // 3.- Validate the position format and get the vertex count
    const auto& positionAccessor = model.accessors[itPos->second];
    if (positionAccessor.type != TINYGLTF_TYPE_VEC3 || positionAccessor.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
        return false;

    auto numVertices = uint32_t(positionAccessor.count);

    // Funny way of avoiding doing malloc (haha)
    std::vector<Vertex> vertices(numVertices);
    uint8_t* vertexData = (uint8_t*)vertices.data();

    // 4.- Load the position information in vertexData.position
    if (!loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex), numVertices, model, itPos->second))
        return false;

    // 5.- Try to load the uv coords in vertexData.texCoord0 (here we are using the second overload of loadAccessorData)
    loadAccessorData(vertexData + offsetof(Vertex, texCoord0), sizeof(Vector2), sizeof(Vertex), numVertices, model, primitive.attributes, "TEXCOORD_0");



    return true;
}
