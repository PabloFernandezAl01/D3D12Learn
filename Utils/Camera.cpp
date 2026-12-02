#include "Globals.h"
#include "Camera.h"
#include "Application.h"
#include "Input/Keyboard.h"
#include "Input/Mouse.h"
#include "Logger.h"

#include <algorithm>
#include <cmath>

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
	Mouse& mouse = Mouse::Get();
	const Mouse::State mouseState = mouse.GetState();
	const bool startedDrag = mouseState.rightButton && !rightMouseWasDown;
	rightMouseWasDown = mouseState.rightButton;

	if (!mouseState.rightButton)
	{
		mouse.SetMode(Mouse::MODE_ABSOLUTE);
		return;
	}

	if (mouseState.positionMode == Mouse::MODE_ABSOLUTE)
	{
		if (startedDrag && !ImGui::GetIO().WantCaptureMouse)
			mouse.SetMode(Mouse::MODE_RELATIVE);
		return;
	}

	Vector3 lookDirection = forward;
	if (mouseState.x != 0 || mouseState.y != 0)
	{
		constexpr float sensitivity = XMConvertToRadians(0.15f);
		constexpr float maxPitch = XMConvertToRadians(89.f);
		const float yaw = std::atan2(lookDirection.x, -lookDirection.z) + sensitivity * float(mouseState.x);
		const float pitch = std::clamp(
			std::asin(std::clamp(lookDirection.y, -1.f, 1.f)) - sensitivity * float(mouseState.y),
			-maxPitch, maxPitch);
		const float cosPitch = std::cos(pitch);
		lookDirection = Vector3(std::sin(yaw) * cosPitch, std::sin(pitch), -std::cos(yaw) * cosPitch);
	}

	Vector3 cameraRight = lookDirection.Cross(Vector3::Up);
	cameraRight.Normalize();

	const Keyboard::State keys = Keyboard::Get().GetState();
	Vector3 movement = lookDirection * (float(keys.W) - float(keys.S))
		+ cameraRight * (float(keys.D) - float(keys.A))
		+ Vector3::Up * (float(keys.E) - float(keys.Q));

	if (movement.LengthSquared() > 1.f)
		movement.Normalize();

	const float speed = (keys.LeftShift || keys.RightShift) ? 12.f : 4.f;
	const Vector3 newEye = eye + movement * speed * std::min(dt, 0.05f);
	LookAt(newEye, newEye + lookDirection, Vector3::Up);
}

void Camera::LookAt(const Vector3& eye, const Vector3& target, const Vector3& up)
{
	const bool viewChanged = this->eye != eye || this->target != target;

	// 1.- Compute FORWARD
	forward = (target - eye);
	forward.Normalize();

	// 2.- Compute RIGHT
	right = forward.Cross(up);
	right.Normalize();

	// 3.- Compute UP
	this->up = right.Cross(forward);
	this->up.Normalize();

	// 4.- Store the target
	this->target = target;

	// 5.- Store the position
	this->eye = eye;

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
	return Matrix::CreateLookAt(eye, target, up) ;
}
