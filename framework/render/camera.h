// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CAMERA
#define FRAMEWORK_CAMERA

#include <framework/math/mat4.h>
#include <framework/math/vec3.h>
#include <framework/math/clipvolume.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCamera
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCamera
	{
	public:
		CCamera();
		virtual ~CCamera();

		void			Look(fp32 DeltaX, fp32 DeltaY);

		void			LookAt(const vec3 &);
		void			Displace(const vec3 &);
		void			GetClipVolumePoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const;

		void			SetPosition(const vec3 &);
		void			SetUpVector(const vec3 &v);
		void			SetForwardVector(const vec3 &);
		void			SetProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

		fp32			GetFieldOfView()								const	{ return m_FieldOfView; }
		fp32			GetFieldOfViewHalf()							const	{ return m_FieldOfView * 0.5f; }
		fp32			GetFarClip()									const	{ return m_FarClip; }
		fp32			GetNearClip()									const	{ return m_NearClip; }
		fp32			GetAspectRatio()								const	{ return m_AspectRatio; }
		vec3			GetRightVector()								const	{ return Normalize(Cross(m_Forward, m_Up)); }
		const vec3&		GetForwardVector()								const	{ return m_Forward; }
		const vec3&		GetUpVector()									const	{ return m_Up; }
		const vec3&		GetPosition()									const	{ return m_Position; }
		const mat4&		GetViewMatrix();
		const mat4&		GetViewMatrixInverse();
		const mat4&		GetViewProjectionMatrix();
		const mat4&		GetProjectionMatrix();
		const mat4&		GetProjectionMatrixInverse();
		const CClipVolume&	GetClipVolume();

	private:
		void			UpdateMatrices();

	protected:
		bool			m_bViewMatrixDirty;
		bool			m_bProjectionMatrixDirty;

		// Lens
		fp32			m_FarClip;
		fp32			m_NearClip;
		fp32			m_FieldOfView;
		fp32			m_AspectRatio;

		// View
		vec3			m_Position;
		vec3			m_Forward;
		vec3			m_Up;
		fp32			m_HAngle;
		fp32			m_VAngle;

		mat4			m_ViewMatrix;
		mat4			m_ViewMatrixInverse;
		mat4			m_ViewProjectionMatrix;
		mat4			m_ProjectionMatrix;
		mat4			m_ProjectionMatrixInverse;

		// ClipVolume
		CClipVolume		m_ClipVolume;
	};

}

#endif
