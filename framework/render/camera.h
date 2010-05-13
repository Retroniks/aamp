// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CAMERA
#define FRAMEWORK_CAMERA

#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/mat4.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		UCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class UCamera
{
public:
	UCamera();
	virtual ~UCamera();

	void			Move(const vec3 &Delta);
	void			Look(const vec2 &Delta);
	void			LookAt(const vec3 &Position);

	void			SetUp(const vec3 &v);
	void			SetForward(const vec3 &);
	void			SetPosition(const vec3 &);

	const vec3&		GetForward()					const	{ return m_Forward; }
	const vec3&		GetPosition()					const	{ return m_Position; }
	const mat4&		GetCameraMat()							{ return GetViewMatInverse(); }
	const mat4&		GetViewMatInverse();
	const mat4&		GetViewMat();

private:
	void			UpdateMatrices();

protected:
	mat4			m_ViewMat;
	mat4			m_ViewMatInverse;

	vec3			m_Up;
	vec3			m_Forward;
	vec3			m_Position;
	fp32			m_HAngle;
	fp32			m_VAngle;

	bool			m_bViewMatDirty;
};

#endif
