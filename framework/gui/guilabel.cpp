// ----------------------------------------------------------------
// File: guilabel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guilabel.h"

using namespace NFramework;

REGISTER_CLASS(CGuiLabel);

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiLabel::Draw(const CGuiSkin *pSkin)
{
	//pSkin->GetFont().Print(m_Position.x, m_Position.y, m_pText);
}
