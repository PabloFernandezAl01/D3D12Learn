#include "Globals.h"
#include "Application.h"
#include "Modules/ModuleInput.h"
#include "Modules/ModuleExc1.h"
#include "Modules/ModuleExc2.h"
#include "Modules/D3D12Module.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleEditor.h"
#include "Utils/Logger.h"

Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    logger = std::make_unique<Logger>();

    modules.push_back(new ModuleInput((HWND)hWnd));

    d3d12 = new D3D12Module((HWND)hWnd, 1280, 720);
    resources = new ModuleResources(d3d12);
    editor = new ModuleEditor(d3d12, (HWND)hWnd);

    // Renderer
    modules.push_back(d3d12);

    // Resources
    modules.push_back(resources);

    //// Exercise 1
    //modules.push_back(new ModuleExc1(d3d12));

    // Exercise 2
    modules.push_back(new ModuleExc2(d3d12, resources));

    // Editor (After the exercises so the windows are in front)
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

    lastMicros = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update microseconds
    uint64_t currentMicros = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMicros = currentMicros - lastMicros;
    lastMicros = currentMicros;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMicros;
    tickList[tickIndex] = elapsedMicros;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update(elapsedMicros);

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }

    /*LOG(*logger, "Esto es un LOG");
    LOG_WARNING(*logger, "Esto es un WARNING");
    LOG_ERROR(*logger, "Hola esto es un ERROR");*/
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
