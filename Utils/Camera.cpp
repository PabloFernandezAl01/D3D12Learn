#include "Globals.h"
#include "Camera.h"

Camera::Camera()
{
	eye = {};
	forward = { 0, 0, -1 };
	target = eye + forward;
	right = Vector3::Right;
	up = Vector3::Up;
	nearPlane = 0.1f;
	farPlane = 1024.f;
	fov = 45.f;
}

Camera::Camera(const Vector3& eye, const Vector3& target, const Vector3& up)
{
	LookAt(eye, target, up);
	nearPlane = 0.1f;
	farPlane = 1024.f;
	fov = 45.f;
}

void Camera::LookAt(const Vector3& eye, const Vector3& target, const Vector3& up)
{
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
}

void Camera::SetPostion(const Vector3& eye)
{
	LookAt(eye, target, up);
}

Matrix Camera::GetViewMatrix() const
{
	return Matrix::CreateLookAt(eye, target, up) ;
}
