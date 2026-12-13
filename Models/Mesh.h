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

    

};
