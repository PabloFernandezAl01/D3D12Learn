#include "Globals.h"
#include "ModuleEditor.h"
#include "ImGUI/ImGuiPass.h"
#include "Modules/D3D12Module.h"

ModuleEditor::ModuleEditor(D3D12Module* d3d12, HWND hWnd) : d3d12(d3d12), hWnd(hWnd) {}

bool ModuleEditor::init()
{
    imGuiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    return true;
}

void ModuleEditor::preRender()
{
    imGuiPass->startFrame();

    ImGui::ShowDemoWindow();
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
