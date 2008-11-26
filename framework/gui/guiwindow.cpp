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
using namespace NGui;

REGISTER_CLASS(CWindow);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CWindow::CWindow()
{
	m_Caption		= "";
	m_Movable		= true;
	m_Resizable		= true;
	m_Visible		= true;
	m_State			= STATE_DEFAULT;
	m_MinSize		= ivec2(100, 100);
	m_DrawBuffer		= -1;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CWindow::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("Window");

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

	m_FormImage = CSkin::CImage(Form, FormBorderSize);
	m_TitleBarImage = CSkin::CImage(TitleBar, TitleBarBorder);
	m_TitleBarActiveImage = CSkin::CImage(TitleBarActive, TitleBarBorder);

	SetMargin( FormBorderSize + ivec2(0, m_TitleBarImage.GetHeight()) );
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CWindow::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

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
		const ivec2 &RootSize = m_pSystem->GetRootElement()->GetSize();
		m_Position = RootSize / 2 - m_Size / 2;
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CWindow::Draw()
{
	if (m_Visible)
	{
		// Draw title bar
		{
			const CBitmapFont &CaptionFont = m_pSkin->GetFont("Regular");
			int TitleBarWidth = m_Size.x;//Min(CaptionFont.GetStringWidth(m_Caption) + 48, m_Size.x);

			if (IsTopElement())
				m_TitleBarActiveImage.DrawTiledH(m_pRenderAdapter, ivec2(0, 0), TitleBarWidth);
			else
				m_TitleBarImage.DrawTiledH(m_pRenderAdapter, ivec2(0, 0), TitleBarWidth);

			// Draw text
			ivec2 TextPosition = m_CaptionOffset;
			m_pRenderAdapter->DrawText(CaptionFont, TextPosition.x, TextPosition.y, m_Caption);
		}

		// Draw form
		{
			ivec2 FormOffset(0, m_TitleBarImage.GetHeight());
			m_FormImage.DrawTiled(m_pRenderAdapter, FormOffset, m_Size - FormOffset);
		}
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CWindow::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_State = STATE_DEFAULT;
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CWindow::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	ivec2 MousePosition = Mouse.GetCursorPosition();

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

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CWindow::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	if (m_State == STATE_RESIZING)
		CreateDrawBuffer();

	m_State = STATE_DEFAULT;

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool CWindow::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	ivec2 MouseMovement = Mouse.GetMovement();

	switch (m_State)
	{
		case STATE_DEFAULT:
			break;

		case STATE_MOVING:
			m_Position += MouseMovement;
			break;

		case STATE_RESIZING:
		{
			int x = Max(m_Size.x + MouseMovement.x, m_MinSize.x);
			int y = Max(m_Size.y + MouseMovement.y, m_MinSize.y);
			SetSize(ivec2(x, y));
			break;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void CWindow::Close()
{
	CloseSignal(CGuiEvent(m_WeakThis.Lock()));
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void CWindow::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);

	if (m_State != STATE_RESIZING)
		CreateDrawBuffer();
}

// ----------------------------------------------------------------
// Name:		CreateDrawBuffer
// Description: None
// ----------------------------------------------------------------
void CWindow::CreateDrawBuffer()
{
	//if (m_DrawBuffer != -1)
	//	m_pRenderAdapter->DestroyDrawBuffer(m_DrawBuffer);

	//m_DrawBuffer = m_pRenderAdapter->CreateDrawBuffer(m_Size);
}
