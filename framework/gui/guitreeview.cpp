// ----------------------------------------------------------------
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guitreeview.h"

using namespace NFramework;

REGISTER_CLASS(CGuiTreeView);

// ----------------------------------------------------------------
// Name:		CGuiTreeView
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTreeView::CGuiTreeView()
{
}

// ----------------------------------------------------------------
// Name:		CGuiTreeView
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTreeView::~CGuiTreeView()
{
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::Initialize()
{
	// Create listview
	m_ListView.Reset(new CGuiListView);
	AddElement(m_ListView.StaticCast<CGuiElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::Draw()
{

}
