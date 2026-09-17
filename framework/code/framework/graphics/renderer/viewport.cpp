// ----------------------------------------------------------------
// File: viewport.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/math/vectormath.h>
#include "viewport.h"

// ----------------------------------------------------------------
// Function:	FViewport
// Description:	N/A
// ----------------------------------------------------------------
FViewport::FViewport()
{
	SetDefault();
}

// ----------------------------------------------------------------
// Function:	FViewport
// Description:	N/A
// ----------------------------------------------------------------
FViewport::FViewport(const ivec2& Dimensions)
{
	SetDefault();
	SetDimensions(Dimensions);
}

// ----------------------------------------------------------------
// Function:	FViewport
// Description:	N/A
// ----------------------------------------------------------------
FViewport::FViewport(const ivec2& Position, const ivec2& Dimensions)
{
	SetDefault();
	SetPosition(Position);
	SetDimensions(Dimensions);
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetDefault()
{
	m_FarClip = 0.0f;
	m_NearClip = 0.0f;
	m_FieldOfView = 0.0f;
	m_ProjectionTransform = mat4::ConstructIdentity();
	m_ProjectionType = PROJECTION_UNDEFINED;

	SetDimensions(ivec2(100, 100));
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetPosition(const ivec2& Position)
{
	if (m_Position != Position)
	{
		m_Position = Position;

		// Update projection matrix
		if (m_ProjectionType == PROJECTION_ORTHOGRAPHIC)
			SetOrthographicProjection();
	}
}

// ----------------------------------------------------------------
// Function:	SetDimensions
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetDimensions(const ivec2& Dimensions)
{
	if (m_Dimensions != Dimensions)
	{
		m_Dimensions = Dimensions;
		m_AspectRatio = float32(m_Dimensions.x) / float32(m_Dimensions.y);
		m_AspectRatioRcp = float32(m_Dimensions.y) / float32(m_Dimensions.x);

		// Update projection matrix
		if (m_ProjectionType == PROJECTION_PERSPECTIVE)
			SetPerspectiveProjection(m_FieldOfView, m_NearClip, m_FarClip);
		else if (m_ProjectionType == PROJECTION_ORTHOGRAPHIC)
			SetOrthographicProjection();
	}
}

// ----------------------------------------------------------------
// Function:	SetPerspectiveProjection
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetPerspectiveProjection(float32 FieldOfView, float32 NearClip, float32 FarClip)
{
	F_ASSERT(FieldOfView > 0.0f && FieldOfView < FMath::Numbers<float32>::PI && FarClip > NearClip);

	m_FarClip = FarClip;
	m_NearClip = NearClip;
	m_FieldOfView = FieldOfView;
	m_ProjectionType = PROJECTION_PERSPECTIVE;

	const mat4 P = FVectorMath::ConstructPerspectiveProjectionMatrix(m_FieldOfView, m_AspectRatio, m_NearClip, m_FarClip);

	SetProjectionTransform(P);
}

// ----------------------------------------------------------------
// Function:	SetOrthographicProjection
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetOrthographicProjection()
{
	const float32 XMin = float32(m_Position.x);
	const float32 XMax = float32(m_Position.x + m_Dimensions.x);
	const float32 YMin = float32(m_Position.y);
	const float32 YMax = float32(m_Position.y + m_Dimensions.y);
	const float32 ZMin = -0x10000;
	const float32 ZMax =  0x10000;

	const mat4 P = FVectorMath::ConstructOrthographicProjectionMatrix(XMin, XMax, YMax, YMin, ZMin, ZMax);

	SetProjectionTransform(P);
	m_NearClip = ZMin;
	m_FieldOfView = 0.0f;
	m_ProjectionType = PROJECTION_ORTHOGRAPHIC;
}

// ----------------------------------------------------------------
// Function:	SetCustomProjection
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetCustomProjection(const mat4& ProjectionTransform)
{
	SetProjectionTransform(ProjectionTransform);

	m_FarClip = 0.0f;
	m_NearClip = 0.0f;
	m_FieldOfView = 0.0f;
	m_ProjectionType = PROJECTION_UNDEFINED;
}

// ----------------------------------------------------------------
// Function:	SetProjectionTransform
// Description:	N/A
// ----------------------------------------------------------------
void FViewport::SetProjectionTransform(const mat4& ProjectionTransform)
{
	m_ProjectionTransform = ProjectionTransform;
}
