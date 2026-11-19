#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>
#include <memory>

class Module;
class D3D12Module;
class ModuleResources;
class ModuleEditor;
class Logger;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

    D3D12Module* getD3D12() { return d3d12; }
    Logger* getLogger() { return logger.get(); }
    
    float        getFPS() const { return 1'000'000.0f * float(MAX_FPS_TICKS) / tickSum; }
    float        getAvgElapsedMicros() const { return tickSum / float(MAX_FPS_TICKS); }
    uint64_t     getElapsedMicros() const { return elapsedMicros; }

    bool         isPaused() const { return paused; }
    bool         setPaused(bool p) { paused = p; return paused; }

private:

    enum { MAX_FPS_TICKS = 30 };
    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;

    uint64_t  lastMicros = 0;
    TickList  tickList = {};
    uint64_t  tickIndex = 0;
    uint64_t  tickSum = 0;
    uint64_t  elapsedMicros = 0;
    bool      paused = false;

    // Modules
    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleEditor* editor = nullptr;

    // Logger
    std::unique_ptr<Logger> logger;

};

extern Application* app;
