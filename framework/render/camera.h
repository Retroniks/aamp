// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCamera
{
public:
	FCamera();
	virtual ~FCamera();

	void			Move(const vec3& Delta);
	void			Look(const vec2& Delta);
	void			LookAt(const vec3& Position);

	void			SetUp(const vec3& v);
	void			SetForward(const vec3&);
	void			SetPosition(const vec3&);
	void			SetMat(const mat4&);

	const FMatrix4&	GetMat();
	const FMatrix4&	GetViewMat();
	vec3			GetUp()							const	{ return m_Up; }
	vec3			GetRight();
	const vec3&		GetForward()					const	{ return m_Forward; }
	const vec3&		GetPosition()					const	{ return m_Position; }

private:
	void			UpdateMatrices();

protected:
	FMatrix4		m_Mat;
	FMatrix4		m_ViewMat;

	vec3			m_Up;
	vec3			m_Forward;
	vec3			m_Position;
	fp32			m_HAngle;
	fp32			m_VAngle;

	bool			m_bViewMatDirty;
};
