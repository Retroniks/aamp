// ----------------------------------------------------------------
// File: color.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "color.h"

// ----------------------------------------------------------------
// Function:	FColor32
// Description:	N/A
// ----------------------------------------------------------------
FColor32::FColor32(const class FColor128f& c)
{
	m_R = F_COLOR_F2IC(c.GetRedF32());
	m_G = F_COLOR_F2IC(c.GetGreenF32());
	m_B = F_COLOR_F2IC(c.GetBlueF32());
	m_A = F_COLOR_F2IC(c.GetAlphaF32());
}

// ----------------------------------------------------------------
// Function:	Saturate
// Description:	N/A
// ----------------------------------------------------------------
void FColor128f::Saturate()
{
	m_R = FClamp01(m_R);
	m_G = FClamp01(m_G);
	m_B = FClamp01(m_B);
	m_A = FClamp01(m_A);
}

// ----------------------------------------------------------------
// Function:	GetSaturated
// Description:	N/A
// ----------------------------------------------------------------
FColor128f FColor128f::GetSaturated() const
{
	FColor128f Copy = *this;
	Copy.Saturate();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	GammaCorrection
// Description:	N/A
// ----------------------------------------------------------------
void FColor128f::GammaCorrection(fp32 Gamma)
{
	m_R = FMath::Pow(m_R, Gamma);
	m_G = FMath::Pow(m_G, Gamma);
	m_B = FMath::Pow(m_B, Gamma);
	m_A = FMath::Pow(m_A, Gamma);
}
