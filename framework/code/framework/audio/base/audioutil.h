// ----------------------------------------------------------------
// File: audioutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/cpu/v128util.h>
#include <framework/base/math/math.h>

// ----------------------------------------------------------------
// Class:		FAudioUtil
// Description:	N/A
// ----------------------------------------------------------------
class FAudioUtil
{
public:
	static constexpr float32 SILENCE_DB = -200.0f;		// dBFS
	static constexpr float32 SILENCE_LINEAR = 1e-10f;	// Linear gain

	static float32 ConvertdB2Linear(float32 dB);
	static float32 ConvertLinear2dB(float32 Linear);
	static v128 ConvertdB2Linear(v128 dB);
	static v128 ConvertLinear2dB(v128 Linear);
};

// ----------------------------------------------------------------
// Function:	ConvertdB2Linear
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE float32 FAudioUtil::ConvertdB2Linear(float32 dB)
{
	const float32 k = 0.1151292546497022842f; // log(10) / 20
	return FMath::Exp(dB * k);
}

// ----------------------------------------------------------------
// Function:	ConvertLinear2dB
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE float32 FAudioUtil::ConvertLinear2dB(float32 Linear)
{
	if (Linear <= SILENCE_LINEAR)
		return SILENCE_DB;

	const float32 k = 8.68588963806503655302f; // 20 / log(10)
	return FMath::Log(Linear) * k;
}

// ----------------------------------------------------------------
// Function:	ConvertdB2Linear (v128)
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE v128 FAudioUtil::ConvertdB2Linear(v128 dB)
{
	const v128 k = v128::Scalar(0.1660964047443681173935159714744695087932415696512290f); // log(10) / (20*log(2))
	return v128Util::Exp2Est(v128::Mul(dB, k));
}

// ----------------------------------------------------------------
// Function:	ConvertLinear2dB (v128)
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE v128 FAudioUtil::ConvertLinear2dB(v128 Linear)
{
	const v128 k = v128::Scalar(6.0205999132796239042747778944898605353637976292421708f); // 20*log(2) / log(10)
	return v128::Mul(v128Util::Log2Est(Linear), k);
}
