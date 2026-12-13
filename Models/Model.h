#pragma once

#include <string>
#include <memory>

class Mesh;

class Model
{
public:

    Model();

    bool Load(const std::string& filePath);

private:

    std::vector<std::unique_ptr<Mesh>> meshes;

};
