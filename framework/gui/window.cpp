// ----------------------------------------------------------------
// File: window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include <framework/base/classfactory.h>
#include <framework/graphics/graphicsdevice.h>
#include "components.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiButton);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiWindow::CGuiWindow()
{
	m_Caption		= "";
	m_CanMove		= false;
	m_Movable		= true;
	m_Resizable		= false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiWindow::CGuiWindow(const char *pCaption, int x, int y, int w, int h)
{
	m_Caption		= pCaption;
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
void CGuiWindow::Initialize(const CGuiSkin &Skin)
{
	const CPropertyContainer &Container = Skin.GetElementContainer("Window");

	ivec4 FormRect;
	ivec2 BorderSize;

	Container.GetValue("Form", FormRect);
	Container.GetValue("BorderSize", BorderSize);

	m_Margin = BorderSize;
	m_FormImage = CGuiSkin::CImage(FormRect, BorderSize);
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::SetProperties(const CPropertyContainer &pc)
{
	pc.GetValue("Size", m_Size);
	pc.GetValue("Caption", m_Caption);
	pc.GetValue("Position", m_Position);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Draw(const CGuiSkin &Skin)
{
	m_FormImage.DrawTiled(m_pRenderAdapter, m_Position, m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::DrawText(const CGuiSkin &Skin)
{
	//Skin.GetFont().Print(m_Position.x + 4, m_Position.y - 1, m_pTitle);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (m_Movable && Button == 0)
		m_CanMove = true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_CanMove = false;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_CanMove)
		m_Position += MouseDelta;
}
