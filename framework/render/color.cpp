// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: color.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "color.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FColor32
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FColor32::FColor32(const class FColor128f& c)
{
	m_R = F_COLOR_F2IC(c.GetRf());
	m_G = F_COLOR_F2IC(c.GetGf());
	m_B = F_COLOR_F2IC(c.GetBf());
	m_A = F_COLOR_F2IC(c.GetAf());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Saturate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FColor128f::Saturate()
{
	m_R = FSaturate(m_R);
	m_G = FSaturate(m_G);
	m_B = FSaturate(m_B);
	m_A = FSaturate(m_A);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSaturated
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FColor128f FColor128f::GetSaturated() const
{
	FColor128f Copy = *this;
	Copy.Saturate();
	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GammaCorrection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FColor128f::GammaCorrection(fp32 Gamma)
{
	m_R = FPow(m_R, Gamma);
	m_G = FPow(m_G, Gamma);
	m_B = FPow(m_B, Gamma);
	m_A = FPow(m_A, Gamma);
}
