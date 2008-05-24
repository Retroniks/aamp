// ----------------------------------------------------------------
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CAMERA
#define FRAMEWORK_CAMERA

#include <framework/math/mat4.h>
#include <framework/math/vector3.h>

namespace NFramework
{
	namespace NInputKit
	{
		class CMouseController;
	}

	//
	// Camera
	//
	class CCamera
	{
	public:
		CCamera();
		virtual ~CCamera();

		virtual void	Update(NInputKit::CMouseController Mouse);

		void			ApplyTransform() const;
		void			ApplyProjection() const;

		void			LookAt(const vec3 &);
		void			LookAlong(const vec3 &);
		void			Displace(const vec3 &);
		void			ComputeFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const;

		void			SetPosition(const vec3 &);
		void			SetUpVector(const vec3 &v)								{ m_Up = v; }
		void			SetFov(fp32 v)											{ m_Fov = v; }
		void			SetFarClip(fp32 v)										{ m_FarClip = v; }
		void			SetNearClip(fp32 v)										{ m_NearClip = v; }
		void			SetUseInfProjection(bool b)								{ m_UseInfProjection = b; }

		const mat4&		GetViewMatrix()									const	{ return m_ViewMatrix; }
		const mat4&		GetViewMatrixInverse()							const	{ return m_ViewMatrixInverse; }
		const vec3&		GetPosition()									const	{ return m_Position; }
		const vec3&		GetViewVector()									const	{ return m_View; }
		const vec3&		GetUpVector()									const	{ return m_Up; }
		fp32			GetFov()										const	{ return m_Fov; }
		fp32			GetNearClip()									const	{ return m_NearClip; }
		fp32			GetFarClip()									const	{ return m_FarClip; }

	private:
		void			UpdateMatrices();

	protected:
		// Projection
		bool			m_UseInfProjection;
		fp32			m_Fov;
		fp32			m_FarClip;
		fp32			m_NearClip;

		// View
		vec3			m_Position;
		vec3			m_View;
		vec3			m_Up;
		fp32			m_HAngle;
		fp32			m_VAngle;

		mat4			m_ViewMatrix;
		mat4			m_ViewMatrixInverse;
	};

}

#endif
