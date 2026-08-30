// ----------------------------------------------------------------
// File: inputresponse.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/math/math.h>
#include "inputresponse.h"

// Presets																Ref       Dead   Expo   Scale  MinGain MaxGain
const FInputResponse::LConfig FInputResponse::ms_PresetLinear		= {	1.0f,     0.0f,  1.0f,  1.0f,  0.0f,   1.0f };
const FInputResponse::LConfig FInputResponse::ms_PresetMouseLook	= {	2000.0f,  0.0f,  1.32f, 1.0f,  1.0f,   4.5f };
const FInputResponse::LConfig FInputResponse::ms_PresetStick		= {	1.0f,     0.15f, 2.5f,  1.0f,  0.0f,   1.0f };

// ----------------------------------------------------------------
// Function:	ApplyMotion
// Description:	N/A
// ----------------------------------------------------------------
vec2 FInputResponse::ApplyMotion(const vec2& Movement, float32 DeltaTime) const
{
	if (DeltaTime <= 0.0f)
		return vec2();

	const float32 Normalized = GetNormalized(vec2::Length(Movement) / DeltaTime);
	if (Normalized <= 0.0f)
		return vec2();

	// Relative input carries the displacement in its magnitude, so the exponent acts on the gain instead
	const float32 Gain = FClamp(FMath::Pow(Normalized, m_Config.m_Exponent - 1.0f), m_Config.m_MinGain, m_Config.m_MaxGain);

	return Movement * (m_Config.m_Scale * Gain);
}

// ----------------------------------------------------------------
// Function:	ApplyDeflection
// Description:	N/A
// ----------------------------------------------------------------
vec2 FInputResponse::ApplyDeflection(const vec2& Deflection) const
{
	const float32 Magnitude = vec2::Length(Deflection);
	if (Magnitude <= 0.0f)
		return vec2();

	const float32 Normalized = GetNormalized(Magnitude);
	if (Normalized <= 0.0f)
		return vec2();

	// Absolute input carries no displacement, so the curve replaces the magnitude and rises continuously from the deadzone edge
	const float32 Curve = FClamp(FMath::Pow(Normalized, m_Config.m_Exponent), m_Config.m_MinGain, m_Config.m_MaxGain);

	return Deflection * (m_Config.m_Scale * Curve / Magnitude);
}

// ----------------------------------------------------------------
// Function:	GetNormalized
// Description:	N/A
// ----------------------------------------------------------------
float32 FInputResponse::GetNormalized(float32 Reference) const
{
	if (Reference <= m_Config.m_Deadzone)
		return 0.0f;

	const float32 Span = FMax(m_Config.m_Reference - m_Config.m_Deadzone, FNumericLimits<float32>::GetEpsilonNormal());

	return (Reference - m_Config.m_Deadzone) / Span;
}
