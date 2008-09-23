// ----------------------------------------------------------------
// File: guimenubar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guimenubar.h"

using namespace NFramework;
using namespace NGui;

REGISTER_CLASS(CMenuBar);

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CMenuBar::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("MenuBar");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CSkin::CImage(Coords, BorderSize);
	m_Size.y = m_Image.GetHeight();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CMenuBar::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);
	m_Size.y = m_Image.GetHeight();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CMenuBar::Draw()
{
	m_Image.DrawTiledH(m_pRenderAdapter, m_Position, m_Size.x);

	ivec2 TextOffset(4, 4);

	m_pRenderAdapter->SetAdditiveColor(ivec4(255, 255, 255, 0));
	m_pRenderAdapter->DrawText(m_pSkin->GetFont("Bold"), m_Position + TextOffset, "File    Edit    Prefab    Build    Options");
	m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
}
