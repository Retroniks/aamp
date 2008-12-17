// ----------------------------------------------------------------
// File: guilabel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guilabel.h"

using namespace NFramework;
using namespace NGui;

REGISTER_CLASS(CLabel);

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CLabel::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont("Regular");

	m_pRenderAdapter->DrawText(Font, m_Position, m_Text);
}
