#include "Globals.h"
#include "Camera.h"
#include "Application.h"
#include "Logger.h"
#include "Modules/D3D12Module.h"
#include "Modules/ModuleInput.h"

Camera::Camera()
{
	eye = {};
	forward = { 0, 0, -1 };
	target = eye + forward;
	right = Vector3::Right;
	up = Vector3::Up;
}

Camera::Camera(const Vector3& eye, const Vector3& target, const Vector3& up)
{
	LookAt(eye, target, up);
}

void Camera::update(float dt)
{
	/*
	* -------------------------  EXPLANATION  -------------------------
	* 
	* MODE_ABSOLUTE: reports the cursor position within the window for editor interaction.
	* MODE_RELATIVE: reports movement deltas for free look, panning, or orbiting.
	*
	* Capture the mouse when a camera gesture starts outside ImGui's mouse capture.
	* Return to absolute mode when no camera gesture is held.
	*/

	ModuleInput& input = *app->getInput();
	const Mouse::ButtonStateTracker& mouseButtons = input.GetMouseTracker();
	const Mouse::State mouseState = mouseButtons.GetLastState();
	const bool mouseCapturedByUI = ImGui::GetIO().WantCaptureMouse;

	const int wheelDelta = input.GetScrollWheelDelta();
	if (wheelDelta != 0 && !mouseCapturedByUI)
		Zoom(wheelDelta);

	const Keyboard::KeyboardStateTracker& keyboard = input.GetKeyboardTracker();
	const Keyboard::State keys = keyboard.GetLastState();
	if (keyboard.IsKeyPressed(Keyboard::Keys::F) && !ImGui::GetIO().WantCaptureKeyboard)
		Focus(Vector3::Zero);

	const bool orbitDown = mouseState.leftButton && (keys.LeftAlt || keys.RightAlt);

	const bool startedDrag = 
		mouseButtons.rightButton == Mouse::ButtonStateTracker::PRESSED
		|| mouseButtons.middleButton == Mouse::ButtonStateTracker::PRESSED
		|| (orbitDown && !orbitWasDown);

	orbitWasDown = orbitDown;

	if (!mouseState.rightButton && !mouseState.middleButton && !orbitDown)
	{
		input.SetMouseMode(Mouse::MODE_ABSOLUTE);
	}
	else if (mouseState.positionMode == Mouse::MODE_ABSOLUTE)
	{
		if (startedDrag && !mouseCapturedByUI)
			input.SetMouseMode(Mouse::MODE_RELATIVE);
	}
	else if (mouseState.middleButton)
	{
		Pan(mouseState.x, mouseState.y);
	}
	else if (orbitDown)
	{
		Orbit(mouseState.x, mouseState.y);
	}
	else
	{
		// 1.- Calculates orientation based on mouse deltas
		const Vector3 lookDirection = CalculateFreeLookDirection(forward, mouseState.x, mouseState.y);

		// 2.- Updates camera position based on WASD
		const Vector3 newEye = CalculateFlyPosition(lookDirection, keys, dt);

		// 3.- Sets camera orientation from new position and target
		LookAt(newEye, newEye + lookDirection, Vector3::Up);
	}
}

Vector3 Camera::CalculateFreeLookDirection(const Vector3& direction, int mouseDeltaX, int mouseDeltaY) const
{
	if (mouseDeltaX == 0 && mouseDeltaY == 0)
		return direction;

	// IMPORTANT: Does not consider Gimbal lock problems

	// 1.- Calculate the new forward vector from mouseDeltaX
	const float yawDelta = XMConvertToRadians(mouseSensitivityX) * float(mouseDeltaX);
	const Quaternion yawRotation = Quaternion::CreateFromAxisAngle(Vector3::Up, -yawDelta);
	const Vector3 yawedForward = Vector3::Transform(direction, yawRotation);

	// 2.- Calculate the new pitch axis
	const Vector3 pitchAxis = yawedForward.Cross(Vector3::Up);

	// 3.- Calculate the pithc rotation on the new pitch axis
	const float pitchDelta = -XMConvertToRadians(mouseSensitivityY) * float(mouseDeltaY);
	const Quaternion pitchRotation = Quaternion::CreateFromAxisAngle(pitchAxis, pitchDelta);

	// 4.- Apply the pitch rotation in the new forward
	return Vector3::Transform(yawedForward, pitchRotation);
}

Vector3 Camera::CalculateFlyPosition(const Vector3& lookDirection, const Keyboard::State& keys, float dt) const
{
	// 1.- Strafe horizontally using the same look direction calculated for this frame.
	Vector3 cameraRight = lookDirection.Cross(Vector3::Up);
	cameraRight.Normalize();

	Vector3 movement = 
		lookDirection * (float(keys.W) - float(keys.S)) // ---> Forward/Backwards
		+ cameraRight * (float(keys.D) - float(keys.A)) + // ---> Right/Left
		Vector3::Up * (float(keys.E) - float(keys.Q)); // ---> Up/Down

	// 2.- Keep diagonal movement within the selected speed.
	if (movement.LengthSquared() > 1.f)
		movement.Normalize();

	// 3.- Calculate speed depending of shift pressed
	const float speed = (keys.LeftShift || keys.RightShift) ? shiftMoveSpeed : moveSpeed;

	// 4.- Make it deltaTime dependant
	return eye + movement * speed * std::min(dt, 0.05f);
}

void Camera::Pan(int mouseDeltaX, int mouseDeltaY)
{
	if (mouseDeltaX == 0 && mouseDeltaY == 0)
		return;

	// Drag the scene with the cursor by translating the camera and its target together.
	const Vector3 displacement = (up * float(mouseDeltaY) - right * float(mouseDeltaX)) * panUnitsPerMouseUnit;
	LookAt(eye + displacement, target + displacement, up);
}

void Camera::Orbit(int mouseDeltaX, int mouseDeltaY)
{
	if (mouseDeltaX == 0 && mouseDeltaY == 0)
		return;

	// Calculate the distance to the texture (centered at the world origin).
	const Vector3& pivot = Vector3::Zero;
	const Vector3 toPivot = pivot - eye;
	const float distance = toPivot.Length();
	if (distance == 0.f)
		return;

	const Vector3 lookDirection = CalculateFreeLookDirection(toPivot / distance, mouseDeltaX, mouseDeltaY);
	LookAt(pivot - lookDirection * distance, pivot, Vector3::Up);
}

void Camera::Zoom(int wheelDelta)
{
	const float notches = static_cast<float>(wheelDelta) / WHEEL_DELTA;
	const Vector3 displacement = forward * (notches * zoomUnitsPerNotch);
	LookAt(eye + displacement, target + displacement, up);
}

void Camera::Focus(const Vector3& position)
{
	const float distance = std::max(focusDistance, nearPlane);
	LookAt(position - forward * distance, position, up);
}

void Camera::LookAt(const Vector3& eye, const Vector3& target, const Vector3& up)
{
	const bool viewChanged = this->eye != eye || this->target != target;

	// Build the camera basis using the supplied up direction as a reference.
	forward = (target - eye);
	forward.Normalize();

	right = forward.Cross(up);
	right.Normalize();

	this->up = right.Cross(forward);
	this->up.Normalize();

	this->target = target;
	this->eye = eye;

	// Logs the camera position and its target position to the output console
	if (app && viewChanged)
		app->getLogger()->Log("Camera Eye (%.3f, %.3f, %.3f) | Target (%.3f, %.3f, %.3f)",
			this->eye.x, this->eye.y, this->eye.z, this->target.x, this->target.y, this->target.z);
}

void Camera::SetPostion(const Vector3& eye)
{
	LookAt(eye, target, up);
}

Matrix Camera::GetViewMatrix() const
{
	return Matrix::CreateLookAt(eye, target, up);
}

Matrix Camera::GetProjectionMatrix() const
{
	const D3D12Module* d3d12 = app->getD3D12();

	const float bufferWidth = static_cast<float>(d3d12->GetBuffersWidth());
	const float bufferHeight = static_cast<float>(d3d12->GetBuffersHeight());

	return Matrix::CreatePerspectiveFieldOfView(XMConvertToRadians(fov), bufferWidth / bufferHeight, nearPlane, farPlane);
}
