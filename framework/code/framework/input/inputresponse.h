// ----------------------------------------------------------------
// File: inputresponse.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/serialize.h>
#include <framework/base/math/vec2.h>

// ----------------------------------------------------------------
// Class:		FInputResponse
// Description:	Maps analog input through a configurable deadzone and gain curve
// ----------------------------------------------------------------
class FInputResponse
{
public:
	struct LConfig
	{
		// Reference magnitude treated as full scale, in input units per second for motion
		float32 m_Reference = 1.0f;
		// Reference magnitude at or below which the output is zero
		float32 m_Deadzone = 0.0f;
		// Curve applied to the normalized reference, 1 is linear and higher boosts the high end
		float32 m_Exponent = 1.0f;
		// Overall output gain
		float32 m_Scale = 1.0f;
		// Lower clamp for the curve term, 1 holds slow relative input at m_Scale
		float32 m_MinGain = 0.0f;
		// Upper clamp for the curve term
		float32 m_MaxGain = 1.0f;
	};

	// Presets
	static const LConfig ms_PresetLinear;
	static const LConfig ms_PresetMouseLook;
	static const LConfig ms_PresetStick;

	// Default constructor
	FInputResponse() = default;
	// Copy constructor
	FInputResponse(const LConfig& Config) : m_Config(Config) { }
	// Default destructor
	~FInputResponse() = default;

	// Set the response configuration
	void SetConfig(const LConfig& Config) { m_Config = Config; }
	// Returns the response configuration
	const LConfig& GetConfig() const { return m_Config; }

	// Transform relative motion such as mouse movement, scaling it by a gain driven by its speed
	vec2 ApplyMotion(const vec2& Movement, float32 DeltaTime) const;
	// Transform an absolute deflection such as a stick position, replacing its magnitude with the curve
	vec2 ApplyDeflection(const vec2& Deflection) const;

private:
	// Returns the deadzone adjusted reference normalized against full scale, or zero when inside the deadzone
	float32 GetNormalized(float32 Reference) const;

private:
	LConfig m_Config;
};

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FInputResponse::LConfig deserialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FInputResponse::LConfig& v)
{
	return s >> v.m_Reference >> v.m_Deadzone >> v.m_Exponent >> v.m_Scale >> v.m_MinGain >> v.m_MaxGain;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FInputResponse::LConfig serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FInputResponse::LConfig& v)
{
	return s << v.m_Reference << v.m_Deadzone << v.m_Exponent << v.m_Scale << v.m_MinGain << v.m_MaxGain;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FInputResponse deserialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FInputResponse& v)
{
	FInputResponse::LConfig Config;
	s >> Config;
	v.SetConfig(Config);

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FInputResponse serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FInputResponse& v)
{
	return s << v.GetConfig();
}
