#pragma once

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

	void SetPostion(const Vector3& eye);
	Vector3 GetPostion() const { return eye; }

	float GetNearPlane() const { return nearPlane; }
	void SetNearPlane(float value) { nearPlane = value; }
	float GetFarPlane() const { return farPlane; }
	void SetFarPlane(float value) { farPlane = value; }

	void SetFOV(float fov) { this->fov = fov; }
	float GetFOV() const { return fov; }

	Matrix GetViewMatrix() const;

private:

	// Position
	Vector3 eye;
	Vector3 target;

	// Orientation
	Vector3 forward;
	Vector3 right;
	Vector3 up;

	float nearPlane = 0.1f;
	float farPlane = 1024.f;
	float fov = 45.f;

	bool rightMouseWasDown = false;

};
