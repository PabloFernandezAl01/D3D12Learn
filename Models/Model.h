#pragma once

#include <string>
#include <memory>

class Mesh;

class Model
{
public:

    Model();

    bool Load(const std::string& filePath);

    inline const std::vector<std::unique_ptr<Mesh>>& GetMeshes() const { return meshes; }

private:

    std::vector<std::unique_ptr<Mesh>> meshes;

};
