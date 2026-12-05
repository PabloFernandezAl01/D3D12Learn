#include "Globals.h"
#include "ModuleInput.h"

#include "Input/GamePad.h"

ModuleInput::ModuleInput(HWND hWnd)
{
    keyboard = std::make_unique<Keyboard>();
    mouse = std::make_unique<Mouse>();
    gamePad = std::make_unique<GamePad>();

    mouse->SetWindow(hWnd);
}

void ModuleInput::updateUnscaled(float)
{
    keyboardTracker.Update(keyboard->GetState());

    const Mouse::State mouseState = mouse->GetState();
    scrollWheelDelta = mouseState.scrollWheelValue - mouseTracker.GetLastState().scrollWheelValue;
    mouseTracker.Update(mouseState);
}

