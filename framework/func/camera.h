// ----------------------------------------------------------------
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_CAMERA_
#define _FRAMEWORK_CAMERA_

#include <framework/math/vector3.h>

namespace NFramework
{

	//
	// Camera
	//
	class CCamera
	{
	public:
		CCamera();
		~CCamera();

		void					Apply() const;

		void					Displace(const vec3 &);
		void					SetPosition(const vec3 &);
		void					SetViewPoint(const vec3 &);
		void					SetViewVector(const vec3 &);
		void					SetViewByMouse(float);

		void					SetUp(const vec3 &_Up)									{ m_Up = _Up; }
		const vec3&				Position()										const	{ return m_Position; }
		const vec3&				ViewVector()									const	{ return m_View; }
		const vec3&				UpVector()										const	{ return m_Up; }
		fp32					HAngle()										const	{ return m_HAngle; }
		fp32					VAngle()										const	{ return m_VAngle; }

	protected:
		vec3					m_Position;
		vec3					m_View;
		vec3					m_Up;
		fp32					m_HAngle;
		fp32					m_VAngle;
	};

}

#endif
