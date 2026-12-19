#include "Globals.h"
#include "Mesh.h"
#include "Application.h"
#include "Modules/ModuleResources.h"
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
            // 8.1 Check that the stride is positive
            // 8.2 Check that the stride is at least the size of one element
        const int byteStride = accessor.ByteStride(bufferView);
        if (byteStride <= 0 || static_cast<std::size_t>(byteStride) < elemSize)
            return false;

        const auto sourceStride = static_cast<std::size_t>(byteStride);

        // 9.- Check that the view fits in the buffer
            // 9.1 Check that the offset is within the buffer
            // 9.2 Check that the view fits in the bytes remaining after the offset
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

bool Mesh::Load(const tinygltf::Model& model, const tinygltf::Primitive& primitive,
    const std::string& name, const std::wstring& resourceNamePrefix)
{
    const ModuleResources* resources = app ? app->getResources() : nullptr;
    if (!resources)
        return false;

    this->name = name;
    materialIndex = primitive.material;

    // ----------------------------------- VERTEX BUFFER ----------------------------------- //

    // 1.- Get the iterator for the Vertex attributes
    auto itPos = primitive.attributes.find("POSITION");
    if (itPos == primitive.attributes.end()) 
        return false; // No position, no geometry data

    // 2.- Check if it's a valid accessor index
    if (itPos->second < 0 || static_cast<std::size_t>(itPos->second) >= model.accessors.size())
        return false;

    // 3.- Validate the position format
    const auto& positionAccessor = model.accessors[itPos->second];
    if (positionAccessor.type != TINYGLTF_TYPE_VEC3 || positionAccessor.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
        return false;

    auto numVertices = uint32_t(positionAccessor.count);

    // Funny way of avoiding doing malloc and free (haha)
    std::vector<Vertex> vertices(numVertices);
    uint8_t* vertexData = (uint8_t*)vertices.data();

    // 4.- Load the position information in vertexData.position
    if (!loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex), numVertices, model, itPos->second))
        return false;

    // 5.- Try to load the uv coords in vertexData.texCoord0 (here we are using the second overload of loadAccessorData)
    loadAccessorData(vertexData + offsetof(Vertex, texCoord0), sizeof(Vector2), sizeof(Vertex), numVertices, model, primitive.attributes, "TEXCOORD_0");
        // TO-DO: Log if there were any errors trying to load the UVs

    // 6.- Try to load the normals in vertexData.normal (here we are using the second overload of loadAccessorData)
    loadAccessorData(vertexData + offsetof(Vertex, normal), sizeof(Vector3), sizeof(Vertex), numVertices, model, primitive.attributes, "NORMAL");
        // TO-DO: Log if there were any errors trying to load the normals

    // 7.- Upload the vertex data to a DEFAULT buffer heap
    vertexBuffer = resources->CreateDefaultBuffer(vertices.data(), vertices.size() * sizeof(Vertex), resourceNamePrefix + L" Vertex Buffer");
    if (!vertexBuffer)
        return false;

    // 8.- Create the view
    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    vertexBufferView.SizeInBytes = numVertices * sizeof(Vertex);
    nVertices = numVertices;


    // ------------------------------------------------------------------------------------ //


    // ----------------------------------- INDEX BUFFER ----------------------------------- //

    const int indicesAccessorIndex = primitive.indices;

    // 1.- If the mesh has no indices treat it as a valid mesh without IBV
    if (indicesAccessorIndex == -1)
    {
        indexBuffer.Reset();
        indexBufferView = {};
        hasIndeces = false;
        nIndeces = 0;
        return true;
    }

    // 2.- Validate the index accessor index
    if (indicesAccessorIndex < 0 || static_cast<std::size_t>(indicesAccessorIndex) >= model.accessors.size())
        return false;

    const auto& indicesAccessor = model.accessors[indicesAccessorIndex];

    // 3.- Validate the index component type
    if (indicesAccessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT &&
        indicesAccessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT &&
        indicesAccessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
        return false;

    auto indexElementSize = uint32_t(tinygltf::GetComponentSizeInBytes(indicesAccessor.componentType));
    const auto& numIndices = uint32_t(indicesAccessor.count);

    std::unique_ptr<uint8_t[]> indices(new uint8_t[numIndices * indexElementSize]);

    // 4.- Copy the indices into a tightly packed array
    if (!loadAccessorData(indices.get(), indexElementSize, indexElementSize, numIndices, model, indicesAccessorIndex))
        return false;

    // 5.- D3D12 has no 8-bit index format: widen to 16 bits
    if (indexElementSize == 1) // 1 means 1 byte
    {
        std::unique_ptr<uint8_t[]> wide(new uint8_t[numIndices * sizeof(uint16_t)]);
        for (uint32_t i = 0; i < numIndices; ++i)
            reinterpret_cast<uint16_t*>(wide.get())[i] = indices[i];

        indices = std::move(wide);
        indexElementSize = sizeof(uint16_t);
    }

    // 6.- Upload the indices to a default-heap buffer
    indexBuffer = resources->CreateDefaultBuffer(indices.get(), numIndices * static_cast<size_t>(indexElementSize), resourceNamePrefix + L" Index Buffer");
    if (!indexBuffer)
        return false;

    // 7.- Fill the index buffer view
    indexBufferView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
    indexBufferView.Format = (indexElementSize == 4) ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
    indexBufferView.SizeInBytes = numIndices * indexElementSize;
    hasIndeces = true;
    nIndeces = numIndices;


    // ------------------------------------------------------------------------------------ //

    return true;
}
