#pragma once

#include "Utils/TinyGltfConfig.h"

class Mesh
{
public:

    struct Vertex
    {
        Vector3 position;
        Vector2 texCoord0;
    };

   Mesh();

   bool Load(const tinygltf::Model& model, const tinygltf::Primitive& primitive);

private:
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};

    ComPtr<ID3D12Resource> indexBuffer;
    D3D12_INDEX_BUFFER_VIEW indexBufferView{};

};
