// ----------------------------------------------------------------
// File: guiwindow.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include <framework/base/classfactory.h>
#include <framework/graphics/graphicsdevice.h>
#include "guirenderadapter.h"
#include "guiwindow.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiWindow);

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

	ivec4 Form;
	ivec4 TitleBar;
	ivec4 TitleBarActive;
	ivec2 TitleBarBorder;
	ivec2 FormBorderSize;

	Container.GetValue("Form", Form);
	Container.GetValue("TitleBar", TitleBar);
	Container.GetValue("TitleBarActive", TitleBarActive);
	Container.GetValue("TitleBarBorder", TitleBarBorder);
	Container.GetValue("FormBorderSize", FormBorderSize);
	Container.GetValue("CaptionOffset", m_CaptionOffset);

	m_FormImage = CGuiSkin::CImage(Form, FormBorderSize);
	m_TitleBarImage = CGuiSkin::CImage(TitleBar, TitleBarBorder);
	m_TitleBarActiveImage = CGuiSkin::CImage(TitleBarActive, TitleBarBorder);
	m_Margin = FormBorderSize + ivec2(0, m_TitleBarImage.GetHeight());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	bool Centered = false;

	p.GetValue("Caption", m_Caption);
	p.GetValue("Movable", m_Movable);
	p.GetValue("Resizable", m_Resizable);
	p.GetValue("Margin", m_Margin);
	p.GetValue("Centered", Centered);
	p.GetValue("Visible", m_Visible);
	p.GetValue("MinSize", m_MinSize);

	if (Centered)
	{
		const ivec2 &RootSize = m_pGuiSystem->GetRootElement()->GetSize();
		m_Position = RootSize / 2 - m_Size / 2;
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Draw(const CGuiSkin *pSkin)
{
	if (m_Visible)
	{
		ivec2 FormOffset(0, m_TitleBarImage.GetHeight());

		if (IsTopElement())
			m_TitleBarActiveImage.DrawTiledH(m_pRenderAdapter, m_Position, m_Size.x);
		else
			m_TitleBarImage.DrawTiledH(m_pRenderAdapter, m_Position, m_Size.x);

		m_FormImage.DrawTiled(m_pRenderAdapter, m_Position + FormOffset, m_Size - FormOffset);
	}
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::DrawText(const CGuiSkin *pSkin)
{
	if (m_Visible)
	{
		ivec2 Position = m_Position + m_CaptionOffset;
		m_pRenderAdapter->DrawText(pSkin->GetFont(), Position.x, Position.y, m_Caption);
	}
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
	else if (Button == NInputKit::MB_MIDDLE)
	{
		if (MousePosition.y < m_Position.y + m_Margin.y)
			Close();
	}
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
	switch (m_State)
	{
		case STATE_DEFAULT:
			break;

		case STATE_MOVING:
			m_Position += MouseDelta;
			break;

		case STATE_RESIZING:
		{
			int x = Max(m_Size.x + MouseDelta.x, m_MinSize.x);
			int y = Max(m_Size.y + MouseDelta.y, m_MinSize.y);
			SetSize(ivec2(x, y));
			break;
		}
	}
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void CGuiWindow::Close()
{
	if (m_pEventHandler)
		m_pEventHandler->OnClose(m_Id);
}
