#include "Globals.h"
#include "ModuleExc2.h"
#include "D3D12Module.h"

ModuleExc2::ModuleExc2(const D3D12Module* d3d12) : d3d12(d3d12), commandList(nullptr) {};

bool ModuleExc2::init()
{
    commandList = d3d12->getCommandList();

    return true;
}

void ModuleExc2::render()
{

}

bool ModuleExc2::cleanUp()
{
    return true;
}
