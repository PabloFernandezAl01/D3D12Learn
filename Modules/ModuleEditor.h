#pragma once

#include "Module.h"
#include <memory>

class ImGuiPass;
class D3D12Module;
class Logger;

class ModuleEditor : public Module
{

public:

    ModuleEditor(D3D12Module* d3d12, HWND hWnd);

    bool init() override;
    void preRender() override;
    void render() override;
    bool cleanUp() override;

private:

    void drawConsole();

    D3D12Module* d3d12;

    HWND hWnd;

    std::unique_ptr<ImGuiPass> imGuiPass;

    Logger* logger;

    bool consoleAutoScroll = true;

};
