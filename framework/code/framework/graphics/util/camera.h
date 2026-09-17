// ----------------------------------------------------------------
// File: camera.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>

// ----------------------------------------------------------------
// Class:		FCamera
// Description:	N/A
// ----------------------------------------------------------------
class FCamera
{
public:
	FCamera();
	~FCamera();

	// Move position
	void Move(const vec3& Delta);
	// Change orientation with two delta angles
	void Look(const vec2& Delta);
	// Change orientation to look at the specified point
	void LookAt(const vec3& Position);

	// Set up vector
	void SetUp(const vec3&);
	// Set forward vector
	void SetForward(const vec3&);
	// Set position
	void SetPosition(const vec3&);

	// Retrns the right vector
	vec3 GetRight();
	// Returns the up vector
	const vec3& GetUp() const { return m_Up; }
	// Returns the forward vector
	const vec3& GetForward() const { return m_Forward; }
	// Returns the position
	const vec3& GetPosition() const { return m_Position; }
	// Returns the view transform
	const mat4&	GetViewTransform();
	// Returns the inverse view transform
	const mat4&	GetInverseViewTransform();

private:
	// Update matrices from vectors
	void UpdateMatrices();

protected:
	mat4 m_ViewTransform;
	mat4 m_InverseViewTransform;

	vec3 m_Up;
	vec3 m_Forward;
	vec3 m_Position;
	float32 m_HAngle;
	float32 m_VAngle;

	bool m_bViewTransformDirty;
};
