// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CAMERA
#define FRAMEWORK_CAMERA

#include <framework/math/mat4.h>
#include <framework/math/vec3.h>
#include <framework/math/frustum.h>

namespace NFramework
{
	class CMouseController;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCamera
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCamera
	{
	public:
		CCamera();
		virtual ~CCamera();

		void			Update(const CMouseController &Mouse);
		void			UpdateFrustum();

		void			LookAt(const vec3 &);
		void			LookAlong(const vec3 &);
		void			Displace(const vec3 &);
		void			GetFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const;

		void			SetPosition(const vec3 &);
		void			SetUpVector(const vec3 &v);
		void			SetProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

		fp32			GetFov()										const	{ return m_Fov; }
		fp32			GetHalfFov()									const	{ return m_Fov * 0.5f; }
		fp32			GetFarClip()									const	{ return m_FarClip; }
		fp32			GetNearClip()									const	{ return m_NearClip; }
		fp32			GetAspectRatio()								const	{ return m_AspectRatio; }
		vec3			GetRightVector()								const	{ return Normalize(Cross(m_View, m_Up)); }
		const vec3&		GetViewVector()									const	{ return m_View; }
		const vec3&		GetUpVector()									const	{ return m_Up; }
		const vec3&		GetPosition()									const	{ return m_Position; }
		const mat4&		GetViewMatrix()									const	{ return m_ViewMatrix; }
		const mat4&		GetViewMatrixInverse()							const	{ return m_ViewMatrixInverse; }
		const mat4&		GetViewProjectionMatrix()						const	{ return m_ViewProjectionMatrix; }
		const mat4&		GetProjectionMatrix()							const	{ return m_ProjectionMatrix; }
		const mat4&		GetProjectionMatrixInverse()					const	{ return m_ProjectionMatrixInverse; }
		const CFrustum&	GetFrustum()									const	{ return m_Frustum; }

	private:
		void			UpdateViewMatrix();
		void			UpdateProjectionMatrix();

	protected:
		// Projection
		fp32			m_Fov;
		fp32			m_AspectRatio;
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
		mat4			m_ViewProjectionMatrix;
		mat4			m_ProjectionMatrix;
		mat4			m_ProjectionMatrixInverse;

		// Frustum
		CFrustum		m_Frustum;
	};

}

#endif
