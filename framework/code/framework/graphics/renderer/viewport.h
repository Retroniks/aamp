// ----------------------------------------------------------------
// File: viewport.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/rect.h>

// ----------------------------------------------------------------
// Class:		FViewport
// Description:	N/A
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
	FViewport();
	explicit FViewport(const ivec2& Dimensions);
	explicit FViewport(const ivec2& Position, const ivec2& Dimensions);

	// Set view rectangle top-left position
	void SetPosition(const ivec2& Position);
	// Set view rectangle dimensions
	void SetDimensions(const ivec2& Size);

	// Set perspective projection
	void SetPerspectiveProjection(float32 FieldOfView, float32 NearClip, float32 FarClip);
	// Set orthographic projection
	void SetOrthographicProjection();
	// Set custom projection
	void SetCustomProjection(const mat4&);

	// Returns view rectangle
	FRect<int> GetRect() const { return FRect<int>::SizeConstruct(m_Position, m_Dimensions); }
	// Returns field of view in radians
	float32 GetFieldOfView() const { return m_FieldOfView; }
	// Returns distance to far clip plane
	float32 GetFarClip() const { return m_FarClip; }
	// Returns distance to near clip plane
	float32 GetNearClip() const { return m_NearClip; }
	// Returns view rectangle width
	int GetWidth() const { return m_Dimensions.x; }
	// Returns view rectangle height
	int GetHeight() const { return m_Dimensions.y; }
	// Returns view rectangle position
	const ivec2& GetPosition() const { return m_Position; }
	// Returns view rectangle dimensions
	const ivec2& GetDimensions() const { return m_Dimensions; }
	// Returns aspect ratio
	float32 GetAspectRatio() const { return m_AspectRatio;; }
	// Returns one over aspect ratio
	float32 GetAspectRatioRcp() const { return m_AspectRatioRcp; }
	// Returns current projection transform
	const mat4& GetProjectionTransform() const { return m_ProjectionTransform; }

private:
	void SetDefault();
	void SetProjectionTransform(const mat4& ProjectionTransform);

private:
	mat4 m_ProjectionTransform;
	ivec2 m_Position;
	ivec2 m_Dimensions;
	float32 m_FieldOfView;
	float32 m_FarClip;
	float32 m_NearClip;
	float32 m_AspectRatio;
	float32 m_AspectRatioRcp;
	LProjection m_ProjectionType;
};
