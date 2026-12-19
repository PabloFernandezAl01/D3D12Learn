#pragma once

#include "Input/Keyboard.h"
#include "Math/SimpleMath.h"

using namespace SimpleMath;

class Camera
{

public:

	Camera();
	Camera(const Vector3& eye, const Vector3& target, const Vector3& up);

	void update(float dt);
	void LookAt(const Vector3& eye, const Vector3& target, const Vector3& up);
	Vector3 GetForward() const { return forward; }

	void SetPosition(const Vector3& eye);
	Vector3 GetPosition() const { return eye; }

	float GetNearPlane() const { return nearPlane; }
	void SetNearPlane(float value) { nearPlane = value; }
	float GetFarPlane() const { return farPlane; }
	void SetFarPlane(float value) { farPlane = value; }

	void SetFOV(float fov) { this->fov = fov; }
	float GetFOV() const { return fov; }

	Matrix GetViewMatrix() const;
	Matrix GetProjectionMatrix() const;

	// -------------------  MOUSE SENSITIVITY  ------------------------- //
	float GetMouseSensitivityX() const { return mouseSensitivityX; }
	void SetMouseSensitivityX(float degreesPerUnit) { mouseSensitivityX = degreesPerUnit; }
	float GetMouseSensitivityY() const { return mouseSensitivityY; }
	void SetMouseSensitivityY(float degreesPerUnit) { mouseSensitivityY = degreesPerUnit; }
	// ---------------------------------------------------------------- //

	// -------------------  CAMERA VELOCITY  -------------------------- //
	float GetMoveSpeed() const { return moveSpeed; }
	void SetMoveSpeed(float unitsPerSecond) { moveSpeed = unitsPerSecond; }
	float GetShiftMoveSpeed() const { return shiftMoveSpeed; }
	void SetShiftMoveSpeed(float unitsPerSecond) { shiftMoveSpeed = unitsPerSecond; }
	// ---------------------------------------------------------------- //

	// -------------------  PAN VELOCITY  -------------------------- //
	float GetPanUnitsPerMouseUnit() const { return panUnitsPerMouseUnit; }
	void SetPanUnitsPerMouseUnit(float worldUnitsPerMouseUnit) { panUnitsPerMouseUnit = worldUnitsPerMouseUnit; }
	// ---------------------------------------------------------------- //

	// -------------------  ZOOM VELOCITY  -------------------------- //
	float GetZoomUnitsPerNotch() const { return zoomUnitsPerNotch; }
	void SetZoomUnitsPerNotch(float worldUnitsPerNotch) { zoomUnitsPerNotch = worldUnitsPerNotch; }
	// ---------------------------------------------------------------- //

	float GetFocusDistance() const { return focusDistance; }
	void SetFocusDistance(float worldUnits) { focusDistance = worldUnits; }

private:

	Vector3 CalculateFreeLookDirection(const Vector3& direction, int mouseDeltaX, int mouseDeltaY) const;
	Vector3 CalculateFlyPosition(const Vector3& lookDirection, const DirectX::Keyboard::State& keys, float dt) const;
	void Pan(int mouseDeltaX, int mouseDeltaY);
	void Orbit(int mouseDeltaX, int mouseDeltaY);
	void Zoom(int wheelDelta);
	void Focus(const Vector3& position);

	// Position
	Vector3 eye;
	Vector3 target;

	// Orientation
	Vector3 forward;
	Vector3 right;
	Vector3 up;

	// Confiuration parameters
	float nearPlane = 0.1f;
	float farPlane = 1024.f;
	float fov = 45.f;
	float mouseSensitivityX = 0.1f;
	float mouseSensitivityY = 0.1f;
	float moveSpeed = 4.f;
	float shiftMoveSpeed = 8.f;
	float panUnitsPerMouseUnit = 0.002f;
	float zoomUnitsPerNotch = 0.5f;
	float focusDistance = 5.f;

	// Orbit starts when either part of the Alt + left-click chord is pressed last.
	bool orbitWasDown = false;

};
