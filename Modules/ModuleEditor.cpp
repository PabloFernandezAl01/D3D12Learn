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

    // DEMO Window
    ImGui::ShowDemoWindow();

    // Console
    drawConsole();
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

void ModuleEditor::drawConsole()
{
    ImGui::SetNextWindowSize(ImVec2(700.0f, 300.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Console"))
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
