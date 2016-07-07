// ----------------------------------------------------------------
// File: audioutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/cpu/v128.h>
#include <framework/base/math/math.h>

// ----------------------------------------------------------------
// Class:		FAudioUtil
// Description: N/A
// ----------------------------------------------------------------
class FAudioUtil
{
public:
	F_FORCEINLINE static fp32 ConvertdB2Linear(fp32 dB);
	F_FORCEINLINE static v128 ConvertdB2Linear(v128 dB);
	F_FORCEINLINE static fp32 ConvertLinear2dB(fp32 Linear);
	F_FORCEINLINE static v128 ConvertLinear2dB(v128 Linear);

	static const fp32 ms_Silence_dB;
	static const fp32 ms_Silence_Linear;
};

// ----------------------------------------------------------------
// Function:	ConvertdB2Linear
// Description: N/A
// ----------------------------------------------------------------
fp32 FAudioUtil::ConvertdB2Linear(fp32 dB)
{
	const fp32 k = 0.1151292546497022842f; // log(10) / 20
	return FMath::Exp(dB * k);
}

//// ----------------------------------------------------------------
//// Function:	ConvertdB2Linear
//// Description: N/A
//// ----------------------------------------------------------------
//v128 FAudioUtil::ConvertdB2Linear(v128 dB)
//{
//	const v128 k = v128_Scalar(0.1151292546497022842f); // log(10) / 20
//	return v128_Exp(v128_Mul(dB, k));
//}

// ----------------------------------------------------------------
// Function:	ConvertLinear2dB
// Description: N/A
// ----------------------------------------------------------------
fp32 FAudioUtil::ConvertLinear2dB(fp32 Linear)
{
	if (Linear <= ms_Silence_Linear)
		return ms_Silence_dB;

	const fp32 k = 8.68588963806503655302f; // 20 / log(10)
	return FMath::Log(Linear) * k;
}

//// ----------------------------------------------------------------
//// Function:	ConvertLinear2dB
//// Description: N/A
//// ----------------------------------------------------------------
//v128 FAudioUtil::ConvertLinear2dB(v128 Linear)
//{
//	const v128 k = v128_Scalar(8.68588963806503655302f); // 20 / log(10)
//	return v128_Mul(v128_Log(linear), k);
//}
