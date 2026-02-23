// ----------------------------------------------------------------
// File: envelope.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/cpu/v128.h>

// ----------------------------------------------------------------
// Class:		FEnvelope
// Description: N/A
// ----------------------------------------------------------------
class alignas(16) FEnvelope
{
public:
	// Initialize envelope
	void Initialize(int SampleRate, float32 Time);

	// Run envelope once
	F_INLINE void Run(float32 Input, float32& State);
	// Run envelope once with a vector representing a scalar value
	F_INLINE void Run(v128 InputScalar, v128& StateScalar);
	// Run envelope four times with a vector representing a four subsequent values
	F_INLINE v128 Run4(v128 InputVector, v128& StateScalar);

private:
	v128 Decay128 = v128::Zero();
	float32 Decay = 0.0f;
};

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
void FEnvelope::Run(float32 Input, float32& rState)
{
	rState = Input + Decay * (rState - Input);
}

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
void FEnvelope::Run(v128 InputScalar, v128& rStateScalar)
{
	rStateScalar = v128::Add(InputScalar, (v128::Mul(Decay128, (v128::Sub(rStateScalar, InputScalar)))));
}

// ----------------------------------------------------------------
// Function:	Run4
// Description: N/A
// ----------------------------------------------------------------
v128 FEnvelope::Run4(v128 InputVector, v128& rStateScalar)
{
	const v128 InputX = v128::Splat<0>(InputVector);
	const v128 InputY = v128::Splat<1>(InputVector);
	const v128 InputZ = v128::Splat<2>(InputVector);
	const v128 InputW = v128::Splat<3>(InputVector);

	const v128 OutputX = v128::Add(InputX, (v128::Mul(Decay128, (v128::Sub(rStateScalar, InputX)))));
	const v128 OutputY = v128::Add(InputY, (v128::Mul(Decay128, (v128::Sub(OutputX, InputY)))));
	const v128 OutputZ = v128::Add(InputZ, (v128::Mul(Decay128, (v128::Sub(OutputY, InputZ)))));
	const v128 OutputW = v128::Add(InputW, (v128::Mul(Decay128, (v128::Sub(OutputZ, InputW)))));

	const v128 OutputXZXZ = v128::InterleaveLow(OutputX, OutputZ);
	const v128 OutputYWYW = v128::InterleaveLow(OutputY, OutputW);
	const v128 OutputXYZW = v128::InterleaveLow(OutputXZXZ, OutputYWYW);

	rStateScalar = OutputW;

	return OutputXYZW;
}
