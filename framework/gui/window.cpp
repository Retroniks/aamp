// ----------------------------------------------------------------
// File: window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/func/string.h>
#include <framework/opengl/opengl.h>
#include "components.h"
#include "skin.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CWindow::CWindow(const char *pTitle, int x, int y, int w, int h)
{
	m_pTitle		= pTitle;
	m_Position.x	= x;
	m_Position.y	= y;
	m_Size.x		= w;
	m_Size.y		= h;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CWindow::Prepare()
{
	m_pComponent = m_pGUI->GetSkin()->GetComponent("window");
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CWindow::Draw(const CSkin &Skin)
{
	//Skin.DrawTiledComponentH(m_pComponent, 0, m_Position, m_Size.x);
	Skin.DrawTiledComponent(m_pComponent, 1, m_Position, m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CWindow::DrawText(const CSkin &Skin)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseDown(const ivec2 &MousePosition, int Button)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseUp(const ivec2 &MousePosition, int Button)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseMove(const ivec2 &MousePosition)
{
}
