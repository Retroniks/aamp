// ----------------------------------------------------------------
// File: window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include <framework/graphics/graphics.h>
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

	m_CanMove		= false;
	m_Movable		= true;
	m_Resizable		= false;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CWindow::Prepare(const CSkin &Skin)
{
	const CPropertyContainer &Container = Skin.GetPropertyContainer().GetContainer("Window");

	vec4 Form;
	vec4 TitleBar;

	Container.GetValue("Form", Form);
	Container.GetValue("TitleBar", TitleBar);

	m_pComponent = Skin.GetComponent("window");
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CWindow::Draw(const CSkin &Skin)
{
	Skin.DrawTiledComponent(m_pComponent, 1, m_Position, m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CWindow::DrawText(const CSkin &Skin)
{
	Skin.GetFont().Print(m_Position.x + 4, m_Position.y - 1, m_pTitle);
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
