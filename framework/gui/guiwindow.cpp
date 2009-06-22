// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/string.h>
#include <framework/base/scoped_ptr.h>
#include <framework/graphics/graphicskit.h>
#include "guirenderadapter.h"
#include "guibutton.h"
#include "guiwindow.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CWindow);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CWindowLook_Standard::Create(const CSkin *pSkin)
{
	static TScopedPtr<CWindowLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		Look.Reset(new CWindowLook_Standard);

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
		Container.GetValue("CaptionOffset", Look->m_CaptionOffset);

		Look->m_FormImage = CSkin::CImage(Form, FormBorderSize);
		Look->m_TitleBarImage = CSkin::CImage(TitleBar, TitleBarBorder);
		Look->m_TitleBarActiveImage = CSkin::CImage(TitleBarActive, TitleBarBorder);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindowLook_Standard::Draw(CRenderAdapter *pRenderAdapter, CSkin *pSkin, CElement *pElement, uint32 Data)
{
	CWindow *pWnd = static_cast<CWindow*>(pElement);

	ivec2 Size = pWnd->GetSize();
	const CString &Caption = pWnd->GetCaption();

	// Draw title bar
	{
		const CBitmapFont &CaptionFont = pSkin->GetFont(FNT_DEFAULT_BOLD);
		int TitleBarWidth = Min(CaptionFont.GetTextWidth(Caption) + 48, Size.x);

		if (Data)
			m_TitleBarActiveImage.DrawTiledH(pRenderAdapter, ivec2(0, 0), TitleBarWidth);
		else
			m_TitleBarImage.DrawTiledH(pRenderAdapter, ivec2(0, 0), TitleBarWidth);

		// Draw text
		ivec2 TextPosition = m_CaptionOffset;
		pRenderAdapter->DrawText(CaptionFont, TextPosition, Caption);
	}

	// Draw form
	{
		ivec2 FormOffset(0, m_TitleBarImage.GetHeight());
		m_FormImage.DrawTiled(pRenderAdapter, FormOffset, Size - FormOffset);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CWindow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CWindow::CWindow()
{
	m_Caption		= "";
	m_State			= STATE_DEFAULT;
	m_MinSize		= ivec2(100, 100);
	m_DrawBuffer	= -1;
	m_Flags			|= FLAG_MOVABLE | FLAG_RESIZABLE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::Initialize()
{
	m_pLook = CWindowLook_Standard::Create(m_pSkin);
	CWindowLook_Standard *pLook = static_cast<CWindowLook_Standard*>(m_pLook);

	SetMargin(pLook->m_FormImage.GetBorderSize() + ivec2(0, pLook->m_TitleBarImage.GetHeight()));

	if (CheckFlag(FLAG_CENTERED))
	{
		const ivec2 &ParentSize = m_pSystem->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::SetProperties(const CPropertyContainer &p)
{
	const char *ppFlagTbl[] = { "Centered", "Movable", "Resizable", 0x0 };

	CElement::SetProperties(p);

	p.GetValue("Caption", m_Caption);
	p.GetValue("Margin", m_Margin);
	p.GetValue("MinSize", m_MinSize);
	p.ParseFlags("Flags", m_Flags, ppFlagTbl, USERFLAGS_BIT);

	if (CheckFlag(FLAG_CENTERED))
	{
		const ivec2 &ParentSize = m_pSystem->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::Draw()
{
	if (!CheckFlag(FLAG_SKIP_DRAW))
	{
		m_pLook->Draw(m_pRenderAdapter, m_pSkin, this, IsTopElement());
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_State = STATE_DEFAULT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CWindow::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	ivec2 MousePosition = Mouse.GetCursorPosition();

	if (Button == NInputKit::MB_LEFT)
	{
		ivec2 ResizeBorder = m_Position + m_Size - ivec2(16, 16);

		if (MousePosition.x >= ResizeBorder.x && MousePosition.y >= ResizeBorder.y)
		{
			if (CheckFlag(FLAG_RESIZABLE))
				m_State = STATE_RESIZING;
		}
		else if (CheckFlag(FLAG_MOVABLE))
		{
			m_State = STATE_MOVING;
		}
	}
	else if (Button == NInputKit::MB_MIDDLE)
	{
		if (MousePosition.y < m_Position.y + 10)
			Close();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CWindow::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	if (m_State == STATE_RESIZING)
		CreateDrawBuffer();

	m_State = STATE_DEFAULT;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Close
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::Close()
{
	Signal_OnClose(CButtonEvent_Click(m_This.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);

	if (m_State != STATE_RESIZING)
		CreateDrawBuffer();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateDrawBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CWindow::CreateDrawBuffer()
{
	//if (m_DrawBuffer != -1)
	//	m_pRenderAdapter->DestroyDrawBuffer(m_DrawBuffer);

	//m_DrawBuffer = m_pRenderAdapter->CreateDrawBuffer(m_Size);
}
