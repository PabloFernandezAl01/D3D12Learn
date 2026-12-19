#include "Globals.h"
#include "Application.h"
#include "Modules/ModuleInput.h"
#include "Modules/ModuleExc1.h"
#include "Modules/ModuleExc2.h"
#include "Modules/ModuleExc3.h"
#include "Modules/ModuleExc4.h"
#include "Modules/ModuleExc5.h"
#include "Modules/ModuleExc6.h"
#include "Modules/D3D12Module.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Modules/ModuleSampler.h"
#include "Modules/ModuleEditor.h"
#include "Modules/ModuleRingBuffer.h"
#include "Utils/Logger.h"
#include "Utils/PlatformHelpers.h"

#include <cmath>
#include <numeric>
#include <thread>


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    logger = std::make_unique<Logger>();

    input = new ModuleInput((HWND)hWnd);
    modules.push_back(input);

    d3d12 = new D3D12Module((HWND)hWnd, 1920, 1080);
    resources = new ModuleResources(d3d12);
    shaderDescriptors = new ModuleShaderDescriptors(d3d12);
    samplers = new ModuleSampler(d3d12);
    ringBuffer = new ModuleRingBuffer(d3d12);


    // Renderer
    modules.push_back(d3d12);

    // Resources
    modules.push_back(resources);
    modules.push_back(shaderDescriptors);
    modules.push_back(samplers);
    modules.push_back(ringBuffer);

    // Exercise 1
    //modules.push_back(new ModuleExc1(d3d12));

    // Exercise 2
    //modules.push_back(new ModuleExc2(d3d12, resources));

    // Exercise 3
    //modules.push_back(new ModuleExc3(d3d12, resources));

    // Exercise 4
    /*auto moduleExc4 = new ModuleExc4(d3d12, resources, shaderDescriptors, samplers);
    modules.push_back(moduleExc4);*/

    // Exercise 5
    /*auto moduleExc5 = new ModuleExc5(d3d12, resources, shaderDescriptors, samplers);
    modules.push_back(moduleExc5);*/

    // Exercise 6
    auto moduleExc6 = new ModuleExc6(d3d12, resources, shaderDescriptors, samplers);
    modules.push_back(moduleExc6);

    // Editor (After the exercises so the UI is in front)
    editor = new ModuleEditor(d3d12, (HWND)hWnd);
    modules.push_back(editor);
}

Application::~Application()
{
    cleanUp();

	for(auto it = modules.rbegin(); it != modules.rend(); ++it)
        delete *it;
}
 
bool Application::init()
{
	bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    eTimer.Reset();

    frameStatistics.deltaTimeHistory.reserve(FrameStatistics::MAX_DELTAS);

	return ret;
}

void Application::update()
{
    if (appPaused)
        return;

    const double frameStart = eTimer.RealTimeSinceStart();

    eTimer.Tick();
    auto rdt = eTimer.RealDeltaTime();

    d3d12->updateHardwareInfo(rdt);

    // Game clock tick
    gTimer.Update(rdt);

    updateFrameStatistics(rdt);

    const float frameDeltaTime = getRealDeltaTime();
    for (Module* module : modules)
        module->updateUnscaled(frameDeltaTime);

    if (gTimer.ShouldUpdate())
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update(gTimer.DeltaTime());
    }

    for (auto it = modules.begin(); it != modules.end(); ++it)
        (*it)->preRender();

    for (auto it = modules.begin(); it != modules.end(); ++it)
        (*it)->render();

    for (auto it = modules.begin(); it != modules.end(); ++it)
        (*it)->postRender();

    const double elapsed = eTimer.RealTimeSinceStart() - frameStart;

    // Limit the FPS
    if (fpsLimit > 0)
    {
        const double sleepTime = (1.0 / fpsLimit) - elapsed;

        /*
        * QUICK EXAMPLE:
        * If I want to limit the FPS to 30 (for example) means that
        * every frame need to last 33,33 milisenconds Why? Because we 
        * know that 60FPS means 16,67 miliseconds for each frame. 
        * If the frame took less than that, let's say 20 miliseconds
        * I have to wait the other 13,33 (33,33-20) milisenconds in order
        * to make the frame long enough. 
        */
        if (sleepTime > 0.0)
        {
            static const DirectX::ScopedHandle frameTimer(CreateWaitableTimerExW(
                nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                TIMER_MODIFY_STATE | SYNCHRONIZE));

            // A negative due time specifies a relative wait in 100 ns units.
            LARGE_INTEGER dueTime{};
            dueTime.QuadPart = -static_cast<LONGLONG>(std::ceil(sleepTime * 10'000'000.0));

            if (!frameTimer || !SetWaitableTimer(frameTimer.get(), &dueTime, 0, nullptr, nullptr, FALSE)
                || WaitForSingleObject(frameTimer.get(), INFINITE) != WAIT_OBJECT_0)
            {
                std::this_thread::sleep_for(std::chrono::duration<double>(sleepTime));
            }
        }
    }
}

void Application::updateFrameStatistics(double realDeltaTime)
{
    auto& history = frameStatistics.deltaTimeHistory;
    const float sample = static_cast<float>(realDeltaTime);

    if (history.size() < FrameStatistics::MAX_DELTAS)
        history.push_back(sample);
    else
    {
        history[frameStatistics.historyOffset] = sample;
        frameStatistics.historyOffset = (frameStatistics.historyOffset + 1) % FrameStatistics::MAX_DELTAS;
    }

    // During the initial fill, only recorded samples contribute to the average.
    const double sum = std::accumulate(history.begin(), history.end(), 0.0);
    frameStatistics.averageDeltaTime = sum / history.size();
    frameStatistics.averageFPS = frameStatistics.averageDeltaTime > 0.0 ? 1.0 / frameStatistics.averageDeltaTime : 0.0;
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
