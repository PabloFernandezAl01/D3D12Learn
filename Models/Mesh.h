#pragma once

#include "Utils/TinyGltfConfig.h"

#include <string>

class Mesh
{
public:

    struct Vertex
    {
        Vector3 position;
        Vector2 texCoord0;
        Vector3 normal;
    };

   Mesh();

   bool Load(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const std::string& name, const std::wstring& resourceNamePrefix);
   const std::string& GetName() const { return name; }

   inline const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const { return vertexBufferView; }
   inline const D3D12_INDEX_BUFFER_VIEW& GetIndexBufferView() const { return indexBufferView; }
   inline int GetNumVertices() const { return nVertices; }
   inline int GetNumIndices() const { return nIndeces; }

   inline bool HasIndeces() const { return hasIndeces; }
   inline int GetMaterialIndex() const { return materialIndex; }

private:

    std::string name;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};

    int nVertices = 0;

    ComPtr<ID3D12Resource> indexBuffer;
    D3D12_INDEX_BUFFER_VIEW indexBufferView{};

    bool hasIndeces = true;
    int nIndeces = 0;

    int materialIndex = -1;

};
