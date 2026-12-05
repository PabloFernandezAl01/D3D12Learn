#pragma once

#include "Module.h"
#include <memory>

class ImGuiPass;
class D3D12Module;
class Logger;
class ModuleExc4;

class ModuleEditor : public Module
{

public:

    ModuleEditor(D3D12Module* d3d12, HWND hWnd, ModuleExc4* moduleExc4);

    bool init() override;
    void preRender() override;
    void render() override;
    bool cleanUp() override;

private:

    void drawMenu();
    void drawAssignment();
    void drawConsole();
    void drawFPSGraph();
    void drawHardwareInfo();

    HWND hWnd;

    D3D12Module* d3d12;
    ModuleExc4* moduleExc4;

    std::unique_ptr<ImGuiPass> imGuiPass;

    // Windows
    bool showAssignment = false;
    bool showConsole = false;
    bool showFPSGraph = false;
    bool showHardwareInfo = false;

    // Logger
    Logger* logger;
    bool consoleAutoScroll = true;
    bool showLogs = true;
    bool showWarnings = true;
    bool showErrors = true;

};
