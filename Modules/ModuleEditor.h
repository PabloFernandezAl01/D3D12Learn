#pragma once

#include "Module.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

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

    // Register during initialization. The callback draws the visible window's contents each frame.
    void RegisterWindow(std::string title, std::function<void()> drawContents);

private:

    struct EditorWindow
    {
        std::string title;
        std::function<void()> drawContents;
        bool visible = true;
    };

    void drawMenu();
    void drawConsole();
    void drawFPSGraph();
    void drawHardwareInfo();

    HWND hWnd;

    D3D12Module* d3d12;

    std::unique_ptr<ImGuiPass> imGuiPass;

    // Windows
    std::vector<EditorWindow> windows;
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
