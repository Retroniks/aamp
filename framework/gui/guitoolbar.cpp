// ----------------------------------------------------------------
// File: guitoolbar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guitoolbar.h"

using namespace NFramework;
using namespace NGui;

REGISTER_CLASS(CToolBar);

// ----------------------------------------------------------------
// Name:		CToolBar
// Description: None
// ----------------------------------------------------------------
NFramework::NGui::CToolBar::CToolBar()
{
}

// ----------------------------------------------------------------
// Name:		~CToolBar
// Description: None
// ----------------------------------------------------------------
NFramework::NGui::CToolBar::~CToolBar()
{
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CToolBar::Initialize()
{
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CToolBar::SetProperties(const CPropertyContainer &)
{
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CToolBar::Draw()
{
	int x = 0;
	int Spacing = 20;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		m_pSkin->Draw16x16Icon(m_pRenderAdapter, ivec2(x, 0), 0);
		x += Spacing;
	}
}

// ----------------------------------------------------------------
// Name:		AddButton
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CToolBar::AddButton(const SButton &Button)
{
	m_Buttons.PushBack(Button);
}
