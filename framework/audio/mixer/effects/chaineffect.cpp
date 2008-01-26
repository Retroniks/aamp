// ----------------------------------------------------------------
// File: chaineffect.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "chaineffect.h"

using namespace NFramework;
using namespace NAudioKit;

// ----------------------------------------------------------------
// Name:		IsDone
// Description: None
// ----------------------------------------------------------------
bool CChainEffect::IsDone(int Position, int Length)
{
	for (int i = 0; i < m_Effects.GetLength(); i++)
		if (!m_Effects[i]->IsDone(Position, Length))
			return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CChainEffect::Reset()
{
	for (int i = 0; i < m_Effects.GetLength(); i++)
		m_Effects[i]->Reset();
}

// ----------------------------------------------------------------
// Name:		AddEffect
// Description: None
// ----------------------------------------------------------------
void CChainEffect::AddEffect(CMixerEffect *pEffect)
{
	m_Effects.InsertLast(pEffect);
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChainEffect::Process(int32 Input, int32 &rOutput)
{
	int32 Temp = Input;

	for (int i = 0; i < m_Effects.GetLength(); i++)
		m_Effects[i]->Process(Temp, Temp);

	rOutput = Temp;
}

// ----------------------------------------------------------------
// Name:		Process
// Description: None
// ----------------------------------------------------------------
void CChainEffect::Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR)
{
	int32 LTemp = InputL;
	int32 RTemp = InputR;

	for (int i = 0; i < m_Effects.GetLength(); i++)
		m_Effects[i]->Process(LTemp, RTemp, LTemp, RTemp);

	rOutputL = LTemp;
	rOutputR = RTemp;
}
