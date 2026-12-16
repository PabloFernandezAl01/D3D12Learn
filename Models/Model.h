#pragma once

#include "Math/SimpleMath.h"

#include <string>
#include <memory>
#include <vector>

class Mesh;
class Material;

class Model
{
public:

    Model();
    ~Model();

    bool Load(const std::string& filePath);

    inline const std::vector<std::unique_ptr<Mesh>>& GetMeshes() const { return meshes; }
    inline const std::vector<std::unique_ptr<Material>>& GetMaterials() const { return materials; }

    const Matrix& GetModelMatrix() const { return modelMatrix; }
    void SetModelMatrix(const Matrix& matrix) { modelMatrix = matrix; }

private:

    std::vector<std::unique_ptr<Mesh>> meshes;
    std::vector<std::unique_ptr<Material>> materials;

    Matrix modelMatrix{};

};
