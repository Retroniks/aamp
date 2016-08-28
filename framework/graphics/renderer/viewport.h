// ----------------------------------------------------------------
// File: viewport.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/rect.h>

// ----------------------------------------------------------------
// Class:		FViewport
// Description: N/A
// ----------------------------------------------------------------
class FViewport
{
	enum LProjection
	{
		PROJECTION_UNDEFINED,
		PROJECTION_PERSPECTIVE,
		PROJECTION_ORTHOGRAPHIC,
	};

public:
	enum LOrigin
	{
		ORIGIN_TOPLEFT,		// (0,0) is top-left
		ORIGIN_NATIVE,		// (0,0) is native to the underlying graphics API
	};

	FViewport();
	explicit FViewport(const ivec2& Dimensions);
	explicit FViewport(const ivec2& Position, const ivec2& Dimensions);

	// Set origin of position (0,0)
	void SetOrigin(LOrigin Origin) { m_Origin = Origin; }
	// Set view rectangle top-left position
	void SetPosition(const ivec2& Position);
	// Set view rectangle dimensions
	void SetDimensions(const ivec2& Size);

	// Set perspective projection
	void SetPerspectiveProjection(fp32 FieldOfView, fp32 NearClip, fp32 FarClip);
	// Set orthographic projection
	void SetOrthographicProjection();
	// Set custom projection
	void SetCustomProjection(const mat4&);

	// Returns view rectangle
	FRect<int> GetRect() const { return FRect<int>::SizeConstruct(m_Position, m_Dimensions); }
	// Returns field of view in radians
	fp32 GetFieldOfView() const { return m_FieldOfView; }
	// Returns distance to far clip plane
	fp32 GetFarClip() const { return m_FarClip; }
	// Returns distance to near clip plane
	fp32 GetNearClip() const { return m_NearClip; }
	// Returns view rectangle width
	int GetWidth() const { return m_Dimensions.x; }
	// Returns view rectangle height
	int GetHeight() const { return m_Dimensions.y; }
	// Returns view rectangle position
	const ivec2& GetPosition() const { return m_Position; }
	// Returns view rectangle dimensions
	const ivec2& GetDimensions() const { return m_Dimensions; }
	// Returns aspect ratio
	fp32 GetAspectRatio() const { return m_AspectRatio;; }
	// Returns one over aspect ratio
	fp32 GetAspectRatioRcp() const { return m_AspectRatioRcp; }
	// Returns current projection matrix
	const mat4& GetProjectionMat() const { return m_ProjectionMat; }
	// Returns the origin
	LOrigin GetOrigin() const { return m_Origin; }

private:
	void SetDefault();
	void SetProjectionMatrix(const mat4& ProjectionMat);

private:
	mat4 m_ProjectionMat;
	ivec2 m_Position;
	ivec2 m_Dimensions;
	fp32 m_FieldOfView;
	fp32 m_FarClip;
	fp32 m_NearClip;
	fp32 m_AspectRatio;
	fp32 m_AspectRatioRcp;
	LProjection m_ProjectionType;
	LOrigin m_Origin;
};
