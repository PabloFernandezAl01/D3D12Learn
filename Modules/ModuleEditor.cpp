#include "Globals.h"
#include "ModuleEditor.h"
#include "ImGUI/ImGuiPass.h"
#include "Modules/D3D12Module.h"
#include "ModuleExc5.h"
#include "Application.h"
#include "Utils/Logger.h"

#include <algorithm>
#include <initializer_list>
#include <cstdio>
#include <utility>

ModuleEditor::ModuleEditor(D3D12Module* d3d12, HWND hWnd, ModuleExc5* assignment)
    : hWnd(hWnd), d3d12(d3d12), moduleExc5(assignment), logger(nullptr)
{
}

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

    // First Assingment
    //if (showFirstAssignment)
    //    drawFirstAssignment();

    // Second Assingment
    if (showSecondAssignment)
        drawSecondAssignment();

    // Console
    if (showConsole)
        drawConsole();

    // FPS and game controls
    if (showFPSGraph)
        drawFPSGraph();

    // Hardware information
    if (showHardwareInfo)
        drawHardwareInfo();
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
            ImGui::MenuItem("Assignment", nullptr, &showFirstAssignment);
            ImGui::MenuItem("Console", nullptr, &showConsole);
            ImGui::MenuItem("FPS Graph", nullptr, &showFPSGraph);
            ImGui::MenuItem("Hardware", nullptr, &showHardwareInfo);
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void ModuleEditor::drawFirstAssignment()
{
    /*if (ImGui::Begin("Assignment", &showAssignment))
    {
        const double averageFPS = app->getFrameStatistics().averageFPS;
        if (averageFPS > 0.0)
            ImGui::Text("Average FPS: %.1f", averageFPS);
        else
            ImGui::TextUnformatted("Average FPS: --");
        ImGui::Separator();

        bool showGrid = moduleExc5->IsGridVisible();
        if (ImGui::Checkbox("Show Grid", &showGrid))
            moduleExc5->SetGridVisible(showGrid);

        bool showWorldAxes = moduleExc5->AreWorldAxesVisible();
        if (ImGui::Checkbox("Show World Axes", &showWorldAxes))
            moduleExc5->SetWorldAxesVisible(showWorldAxes);

        using SamplerType = ModuleSampler::Type;
        struct SamplerOption
        {
            SamplerType type;
            const char* label;
        };
        constexpr SamplerOption options[] = {
            { SamplerType::LinearWrap, "Wrap with Bilinear filtering" },
            { SamplerType::LinearClamp, "Clamp with Bilinear filtering" },
            { SamplerType::PointWrap, "Wrap with Point filtering" },
            { SamplerType::PointClamp, "Clamp with Point filtering" }
        };

        const SamplerType activeSampler = moduleExc5->GetActiveSampler();
        const auto activeOption = std::ranges::find(options, activeSampler, &SamplerOption::type);
        const char* preview = activeOption != std::end(options) ? activeOption->label : "";
        if (ImGui::BeginCombo("Sampler", preview))
        {
            for (const SamplerOption& option : options)
            {
                const bool selected = option.type == activeSampler;
                if (ImGui::Selectable(option.label, selected))
                    moduleExc5->SetActiveSampler(option.type);
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
    ImGui::End();*/
}

void ModuleEditor::drawSecondAssignment()
{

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
    {
        app->resumeGame();
        logger->Log("Simulation resumed.");
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop"))
    {
        app->pauseGame();
        logger->Log("Simulation stopped.");
    }
    ImGui::SameLine();
    if (ImGui::Button("PlayOneFrame"))
    {
        app->playOneFrame();
        logger->Log("Single simulation frame requested.");
    }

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

void ModuleEditor::drawHardwareInfo()
{
    ImGui::SetNextWindowSize(ImVec2(520.0f, 580.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Hardware", &showHardwareInfo))
    {
        ImGui::End();
        return;
    }

    const auto& info = d3d12->getHardwareInfo();
    ImGui::TextDisabled("Video memory refresh: 0.5 s. Other data: startup snapshot.");

    using Row = std::pair<const char*, std::string>;
    const auto drawSection = [](const char* title, const char* tableId,
        std::initializer_list<Row> rows)
    {
        if (!ImGui::CollapsingHeader(title, ImGuiTreeNodeFlags_DefaultOpen))
            return;

        if (ImGui::BeginTable(tableId, 2,
            ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH))
        {
            ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

            for (const auto& row : rows)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(row.first);
                ImGui::TableSetColumnIndex(1);
                ImGui::TextWrapped("%s", row.second.c_str());
            }

            ImGui::EndTable();
        }
    };

    const auto memoryValue = [](UINT64 bytes, double unit, bool available) -> std::string
    {
        if (!available)
            return "--";
        char text[64];
        std::snprintf(text, sizeof(text), "%.1f", static_cast<double>(bytes) / unit);
        return text;
    };
    const auto identifier = [](UINT value, bool available) -> std::string
    {
        if (!available)
            return "--";
        char text[32];
        std::snprintf(text, sizeof(text), "0x%04X", value);
        return text;
    };
    const auto version = [](UINT major, UINT minor, bool available) -> std::string
    {
        return available ? std::to_string(major) + "." + std::to_string(minor) : "--";
    };
    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;

    drawSection("GPU", "GPUProperties", {
        { "Name", info.gpuName.empty() ? "--" : info.gpuName },
        { "Vendor", info.gpuAvailable ? info.gpuVendor : "--" },
        { "Vendor ID", identifier(info.vendorId, info.gpuAvailable) },
        { "Device ID", identifier(info.deviceId, info.gpuAvailable) },
        { "Dedicated memory (MiB)", memoryValue(info.dedicatedVideoMemory, MiB, info.gpuAvailable) }
    });

    drawSection("Video memory", "VideoMemoryProperties", {
        { "Budget (MiB)", memoryValue(info.videoMemory.Budget, MiB, info.videoMemoryAvailable) },
        { "Process usage (MiB)", memoryValue(info.videoMemory.CurrentUsage, MiB, info.videoMemoryAvailable) },
        { "Available for reservation (MiB)", memoryValue(info.videoMemory.AvailableForReservation, MiB, info.videoMemoryAvailable) },
        { "Current reservation (MiB)", memoryValue(info.videoMemory.CurrentReservation, MiB, info.videoMemoryAvailable) }
    });

    drawSection("DirectX 12 capabilities", "DeviceCapabilities", {
        { "Supported feature level", version(static_cast<UINT>(info.featureLevel) >> 12,
            (static_cast<UINT>(info.featureLevel) >> 8) & 0xF, info.featureLevelAvailable) },
        { "Supported shader model", version(static_cast<UINT>(info.shaderModel) >> 4,
            static_cast<UINT>(info.shaderModel) & 0xF, info.shaderModelAvailable) },
        { "Resource binding tier", info.resourceBindingTierAvailable
            ? std::to_string(static_cast<UINT>(info.resourceBindingTier)) : "--" }
    });

    drawSection("System RAM", "SystemMemoryProperties", {
        { "Total physical memory (GiB)", memoryValue(info.totalPhysicalMemory, GiB, info.systemMemoryAvailable) },
        { "Available physical memory (GiB)", memoryValue(info.availablePhysicalMemory, GiB, info.systemMemoryAvailable) }
    });

    drawSection("CPU", "CPUProperties", {
        { "Physical cores", info.cpuAvailable ? std::to_string(info.physicalCores) : "--" },
        { "Logical processors", info.cpuAvailable ? std::to_string(info.logicalProcessors) : "--" },
        { "Total L1 cache (KiB)", memoryValue(info.cacheBytes[0], KiB, info.cpuAvailable) },
        { "Total L2 cache (KiB)", memoryValue(info.cacheBytes[1], KiB, info.cpuAvailable) },
        { "Total L3 cache (KiB)", memoryValue(info.cacheBytes[2], KiB, info.cpuAvailable) }
    });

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
