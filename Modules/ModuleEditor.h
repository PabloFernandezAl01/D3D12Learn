#pragma once

#include "Module.h"

class ModuleEditor : public Module
{
public:
    bool init() override;
    void preRender() override;
    void render() override;
    bool cleanUp() override;
};
