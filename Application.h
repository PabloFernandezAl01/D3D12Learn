#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>
#include <memory>
#include <string>

#include "Utils/GameTimer.h"
#include "Utils/EngineTimer.h"

class Module;
class ModuleInput;
class D3D12Module;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class ModuleEditor;
class ModuleExc4;
class ModuleExc5;
class ModuleRingBuffer;
class Logger;

class Application
{
public:

    struct FrameStatistics
    {
        // Populate these from the real, unscaled engine delta, in seconds.
        double averageDeltaTime = 0.0;
        double averageFPS = 0.0;
        std::vector<float> deltaTimeHistory;
        static const int MAX_DELTAS = 100;

        // Index of the oldest sample. Keep zero until the cyclic history wraps.
        int historyOffset = 0;
    };

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool init();
	void update();
	bool cleanUp();

    D3D12Module* getD3D12() { return d3d12; }
    ModuleResources* getResources() const { return resources; }
    ModuleShaderDescriptors* getShaderDescriptors() const { return shaderDescriptors; }
    ModuleSampler* getSamplers() const { return samplers; }
    ModuleRingBuffer* getRingBuffer() const { return ringBuffer; }
    ModuleInput* getInput() { return input; }
    Logger* getLogger() { return logger.get(); }
    ModuleEditor* GetModuleEditor() const { return editor; }

    const std::string& getEngineName() const { return engineName; }

    int getFPSLimit() const { return fpsLimit; }
    void setFPSLimit(int value) { fpsLimit = value; }
    float getRealDeltaTime() const { return static_cast<float>(eTimer.RealDeltaTime()); }
    float getTimeScale() const { return timeScale; }
    void setTimeScale(float value) { timeScale = value; gTimer.SetScale(timeScale); }

    FrameStatistics& getFrameStatistics() { return frameStatistics; }
    const FrameStatistics& getFrameStatistics() const { return frameStatistics; }

    bool isPaused() const { return appPaused; }
    void setPaused(bool p) { appPaused = p; }

    void pauseGame() { gTimer.Stop(); }
    void resumeGame() { gTimer.Play(); }
    void playOneFrame() { gTimer.Stop(); gTimer.PlayOneFrame(); }

private:

    void updateFrameStatistics(double realDeltaTime);

    std::vector<Module*> modules;

    std::string engineName = "Brave Engine";
    bool appPaused = false;

    // Runtime Configuration
    EngineTimer eTimer{};
    GameTimer gTimer{};
    int fpsLimit = 0; // Zero means unlimited.
    float timeScale = 1.0f;
    FrameStatistics frameStatistics;

    // Modules
    ModuleInput* input = nullptr;
    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* samplers = nullptr;
    ModuleEditor* editor = nullptr;
    ModuleRingBuffer* ringBuffer = nullptr;

    // Logger
    std::unique_ptr<Logger> logger;

};

extern Application* app;
