#pragma once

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

private:

    std::vector<std::unique_ptr<Mesh>> meshes;
    std::vector<std::unique_ptr<Material>> materials;

};
