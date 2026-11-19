#include "Globals.h"
#include "ModuleEditor.h"
#include "ImGUI/ImGuiPass.h"
#include "Modules/D3D12Module.h"
#include "Application.h"
#include "Utils/Logger.h"

ModuleEditor::ModuleEditor(D3D12Module* d3d12, HWND hWnd) : d3d12(d3d12), hWnd(hWnd), logger(nullptr) {}

bool ModuleEditor::init()
{
    imGuiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    logger = app->getLogger();

    return true;
}

void ModuleEditor::preRender()
{
    imGuiPass->startFrame();

    // Menu
    drawMenu();

    // DEMO Window
    if (showDemo)
        ImGui::ShowDemoWindow();

    // Console
    if (showConsole)
        drawConsole();

    if (showFPSGraph)
        drawFPSGraph();
}

void ModuleEditor::render()
{
    imGuiPass->record(d3d12->getCommandList());
}

bool ModuleEditor::cleanUp()
{
    if (imGuiPass)
    {
        d3d12->flush();
        imGuiPass.reset();
    }

    return true;
}

void ModuleEditor::drawMenu()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Windows"))
        {
            ImGui::MenuItem("Console", nullptr, &showConsole);
            ImGui::MenuItem("Demo", nullptr, &showDemo);
            ImGui::MenuItem("FPS Graph", nullptr, &showFPSGraph);
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void ModuleEditor::drawFPSGraph()
{
    ImGui::SetNextWindowSize(ImVec2(480.0f, 460.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("FPS Graph", &showFPSGraph))
    {
        ImGui::End();
        return;
    }

    ImGui::Text("Engine: %s", app->getEngineName().c_str());
    ImGui::Separator();

    if (ImGui::Button("Play"))
        app->resumeGame();
    ImGui::SameLine();
    if (ImGui::Button("Stop"))
        app->pauseGame();
    ImGui::SameLine();
    if (ImGui::Button("PlayOneFrame"))
        app->playOneFrame();

    ImGui::Separator();

    int fpsLimit = app->getFPSLimit();
    ImGui::SetNextItemWidth(-150.0f);
    if (ImGui::SliderInt("Max FPS", &fpsLimit, 0, 240))
        app->setFPSLimit(fpsLimit);
    ImGui::TextDisabled("0 = unlimited");

    float timeScale = app->getTimeScale();
    ImGui::SetNextItemWidth(-150.0f);
    if (ImGui::SliderFloat("Time scale", &timeScale, 0.0f, 4.0f, "%.2fx"))
        app->setTimeScale(timeScale);

    ImGui::Separator();
    const auto& stats = app->getFrameStatistics();
    if (stats.averageFPS > 0.0)
        ImGui::Text("Average FPS: %.1f", stats.averageFPS);
    else
        ImGui::TextUnformatted("Average FPS: --");

    ImGui::TextDisabled("Real frame time (unscaled)");

    // Unit conversion belongs to presentation; both plots share the same history.
    struct PlotData
    {
        const std::vector<float>* samples;
        float multiplier;
    };
    const auto getSample = [](void* data, int index) -> float
    {
        const auto& plot = *static_cast<const PlotData*>(data);
        return (*plot.samples)[index] * plot.multiplier;
    };

    const int count = static_cast<int>(stats.deltaTimeHistory.size());
    const int offset = count > 0 ? (stats.historyOffset % count + count) % count : 0;
    const float graphWidth = ImGui::GetContentRegionAvail().x;

    ImGui::Text("Seconds (average): %.4f s", stats.averageDeltaTime);
    PlotData seconds{ &stats.deltaTimeHistory, 1.0f };
    ImGui::PlotHistogram("##FrameSeconds", getSample, &seconds, count, offset,
        count == 0 ? "No samples yet" : nullptr, 0.0f, FLT_MAX, ImVec2(graphWidth, 110.0f));

    ImGui::Text("Milliseconds (average): %.2f ms", stats.averageDeltaTime * 1000.0);
    PlotData milliseconds{ &stats.deltaTimeHistory, 1000.0f };
    ImGui::PlotHistogram("##FrameMilliseconds", getSample, &milliseconds, count, offset,
        count == 0 ? "No samples yet" : nullptr, 0.0f, FLT_MAX, ImVec2(graphWidth, 110.0f));

    ImGui::End();
}

void ModuleEditor::drawConsole()
{
    ImGui::SetNextWindowSize(ImVec2(700.0f, 300.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Console", &showConsole))
    {
        ImGui::End();
        return;
    }

    if (ImGui::Button("Clear"))
        logger->Clear();

    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &consoleAutoScroll);
    ImGui::SameLine();
    ImGui::Checkbox("Log", &showLogs);
    ImGui::SameLine();
    ImGui::Checkbox("Warning", &showWarnings);
    ImGui::SameLine();
    ImGui::Checkbox("Error", &showErrors);
    ImGui::Separator();

    if (ImGui::BeginChild("ConsoleMessages", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
    {
        // Follow new messages only when the user was already at the bottom.
        const bool followMessages = consoleAutoScroll &&
            ImGui::GetScrollY() >= ImGui::GetScrollMaxY();

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 2.0f));

        // Read the Logger entries and draw each message
        for (const auto& entry : logger->GetEntries())
        {
            if (entry.level == Logger::Level::Log && !showLogs)
                continue;

            if (entry.level == Logger::Level::Warning && !showWarnings)
                continue;

            if (entry.level == Logger::Level::Error && !showErrors)
                continue;

            const auto color = Logger::GetLevelColor(entry.level);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(color.r, color.g, color.b, color.a));
            ImGui::TextUnformatted(entry.message.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::PopStyleVar();

        if (followMessages)
            ImGui::SetScrollHereY(1.0f);
    }

    ImGui::EndChild();
    ImGui::End();
}
