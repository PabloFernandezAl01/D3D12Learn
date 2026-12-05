#pragma once

#include "Module.h"
#include "Input/Keyboard.h"
#include "Input/Mouse.h"

namespace DirectX { class GamePad; }

class ModuleInput : public Module
{
public:

    ModuleInput(HWND hWnd);
    void updateUnscaled(float dt) override;

    const Keyboard::KeyboardStateTracker& GetKeyboardTracker() const { return keyboardTracker; }
    const Mouse::ButtonStateTracker& GetMouseTracker() const { return mouseTracker; }
    int GetScrollWheelDelta() const { return scrollWheelDelta; }
    void SetMouseMode(Mouse::Mode mode) { mouse->SetMode(mode); }

private:
    std::unique_ptr<Keyboard> keyboard;
    std::unique_ptr<Mouse> mouse;
    std::unique_ptr<GamePad> gamePad;
    Keyboard::KeyboardStateTracker keyboardTracker;
    Mouse::ButtonStateTracker mouseTracker;
    int scrollWheelDelta = 0;
};
