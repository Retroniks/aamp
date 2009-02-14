// ----------------------------------------------------------------
// File: guilabel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "guilabel.h"

using namespace NFramework;
using namespace NGui;

FW_REGISTER_CLASS(CLabel);

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CLabel::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	p.GetValue("Text", m_Text);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CLabel::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	m_pRenderAdapter->DrawText(Font, ivec2(0, 0), m_Text);
}
