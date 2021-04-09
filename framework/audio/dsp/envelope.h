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
class F_ALIGN(16) FEnvelope
{
public:
	// Initialize envelope
	void Initialize(int SampleRate, fp32 Time);

	// Run envelope once
	F_INLINE void Run(fp32 Input, fp32& State);
	// Run envelope once with a vector representing a scalar value
	F_INLINE void Run(v128 InputScalar, v128& StateScalar);
	// Run envelope four times with a vector representing a four subsequent values
	F_INLINE v128 Run4(v128 InputVector, v128& StateScalar);

private:
	v128 Decay128 = v128_Zero();
	fp32 Decay = 0.0f;
};

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
void FEnvelope::Run(fp32 Input, fp32& rState)
{
	rState = Input + Decay * (rState - Input);
}

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
void FEnvelope::Run(v128 InputScalar, v128& rStateScalar)
{
	rStateScalar = v128_Add(InputScalar, (v128_Mul(Decay128, (v128_Sub(rStateScalar, InputScalar)))));
}

// ----------------------------------------------------------------
// Function:	Run4
// Description: N/A
// ----------------------------------------------------------------
v128 FEnvelope::Run4(v128 InputVector, v128& rStateScalar)
{
	const v128 InputX = v128_Splat(InputVector, 0);
	const v128 InputY = v128_Splat(InputVector, 1);
	const v128 InputZ = v128_Splat(InputVector, 2);
	const v128 InputW = v128_Splat(InputVector, 3);

	const v128 OutputX = v128_Add(InputX, (v128_Mul(Decay128, (v128_Sub(rStateScalar, InputX)))));
	const v128 OutputY = v128_Add(InputY, (v128_Mul(Decay128, (v128_Sub(OutputX, InputY)))));
	const v128 OutputZ = v128_Add(InputZ, (v128_Mul(Decay128, (v128_Sub(OutputY, InputZ)))));
	const v128 OutputW = v128_Add(InputW, (v128_Mul(Decay128, (v128_Sub(OutputZ, InputW)))));

	const v128 OutputXZXZ = v128_MergeLow(OutputX, OutputZ);
	const v128 OutputYWYW = v128_MergeLow(OutputY, OutputW);
	const v128 OutputXYZW = v128_MergeLow(OutputXZXZ, OutputYWYW);

	rStateScalar = OutputW;

	return OutputXYZW;
}
