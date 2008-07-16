// ----------------------------------------------------------------
// File: window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include <framework/graphics/graphicsdevice.h>
#include "components.h"
#include "guiskin.h"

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

	m_CanMove		= false;
	m_Movable		= true;
	m_Resizable		= false;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CWindow::Initialize(const CGuiSkin &Skin)
{
	const CPropertyContainer &Container = Skin.GetElementContainer("Window");

	vec4 FormRect;
	vec2 BorderSize;

	Container.GetValue("Form", FormRect);
	Container.GetValue("BorderSize", BorderSize);

	m_FormImage = CGuiSkin::CImage(FormRect, BorderSize);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CWindow::Draw(const CGuiSkin &Skin)
{
	//m_FormImage.DrawTiled(m_Position, m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CWindow::DrawText(const CGuiSkin &Skin)
{
	//Skin.GetFont().Print(m_Position.x + 4, m_Position.y - 1, m_pTitle);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (m_Movable && Button == 0)
		m_CanMove = true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_CanMove = false;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_CanMove)
		m_Position += MouseDelta;
}
