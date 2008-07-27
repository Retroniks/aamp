// ----------------------------------------------------------------
// File: guiwindow.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include <framework/base/classfactory.h>
#include <framework/graphics/graphicsdevice.h>
#include "guirenderadapter.h"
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
	m_Movable		= true;
	m_Resizable		= true;
	m_Visible		= true;
	m_State			= STATE_DEFAULT;
	m_MinSize		= ivec2(100, 100);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("Window");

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
	bool Centered = false;

	pc.GetValue("Size", m_Size);
	pc.GetValue("Caption", m_Caption);
	pc.GetValue("Position", m_Position);
	pc.GetValue("Movable", m_Movable);
	pc.GetValue("Resizable", m_Resizable);
	pc.GetValue("Margin", m_Margin);
	pc.GetValue("Centered", Centered);
	pc.GetValue("Visible", m_Visible);

	if (Centered)
	{
		m_Position.x = 1024 / 2 - m_Size.x / 2;
		m_Position.y = 768 / 2 - m_Size.y / 2;
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Draw(const CGuiSkin *pSkin)
{
	if (m_Visible)
		m_FormImage.DrawTiled(m_pRenderAdapter, m_Position, m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::DrawText(const CGuiSkin *pSkin)
{
	if (m_Visible)
		m_pRenderAdapter->DrawText(pSkin->GetFont(), m_Position.x + 4, m_Position.y + 1, m_Caption);
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseLeave()
{
	m_State = STATE_DEFAULT;
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		ivec2 ResizeBorder = m_Position + m_Size - m_Margin;

		if (MousePosition.x >= ResizeBorder.x && MousePosition.y >= ResizeBorder.y)
		{
			if (m_Resizable)
				m_State = STATE_RESIZING;
		}
		else if (m_Movable)
		{
			m_State = STATE_MOVING;
		}
	}

	m_pGuiSystem->MakeElementOnTop(m_WeakThis.Lock());
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_State = STATE_DEFAULT;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	const int SnapDistance = 15;

	switch (m_State)
	{
		case STATE_DEFAULT:
			break;

		case STATE_MOVING:
			m_Position += MouseDelta;
			break;

		case STATE_RESIZING:
			m_Size.x = Max(m_Size.x + MouseDelta.x, m_MinSize.x);
			m_Size.y = Max(m_Size.y + MouseDelta.y, m_MinSize.y);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Close()
{
	m_pGuiSystem->RemoveElement(m_WeakThis.Lock());
}
