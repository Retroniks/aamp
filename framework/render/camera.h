// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CAMERA
#define FRAMEWORK_CAMERA

#include <framework/math/mat4.h>
#include <framework/math/vec3.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CCamera
{
public:
	CCamera();
	virtual ~CCamera();

	void			Move(const vec3 &);
	void			Look(fp32 DeltaX, fp32 DeltaY);
	void			LookAt(const vec3 &);

	void			SetUp(const vec3 &v);
	void			SetForward(const vec3 &);
	void			SetPosition(const vec3 &);

	vec3			GetRight()						const	{ return Normalize(Cross(m_Forward, m_Up)); }
	const vec3&		GetUp()							const	{ return m_Up; }
	const vec3&		GetForward()					const	{ return m_Forward; }
	const vec3&		GetPosition()					const	{ return m_Position; }
	const mat4&		GetViewMatrix();
	const mat4&		GetViewMatrixInverse();

private:
	void			UpdateMatrices();

protected:
	bool			m_bViewMatrixDirty;

	// View
	vec3			m_Position;
	vec3			m_Forward;
	vec3			m_Up;
	fp32			m_HAngle;
	fp32			m_VAngle;

	mat4			m_ViewMatrix;
	mat4			m_ViewMatrixInverse;
};

#endif
