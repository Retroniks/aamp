// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/string.h>
#include <framework/render/canvas.h>
#include "guibutton.h"
#include "guiwindow.h"
#include "guiskin.h"

F_CLASS_REGISTER(CGTK_Window);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_WindowLook_Standard::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_WindowLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		Look.Reset(FNew CGTK_WindowLook_Standard);

		const FRegistry<> &Container = pSkin->GetElementContainer("Window");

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

		Look->m_SkinPart_Form = CGTK_SkinPart(Form, FormBorderSize);
		Look->m_SkinPart_TitleBar = CGTK_SkinPart(TitleBar, TitleBarBorder);
		Look->m_SkinPart_TitleBarActive = CGTK_SkinPart(TitleBarActive, TitleBarBorder);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_WindowLook_Standard::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	CGTK_Window *pWnd = static_cast<CGTK_Window*>(pElement);

	ivec2 Size = pWnd->GetSize();
	const FString &Caption = pWnd->GetCaption();

	// Paint title bar
	{
		int FontSize = pElement->GetDefaultFontSize();
		FFont *pFont = pSkin->GetFont(GTK_FONT_DEFAULT_BOLD);

		int TitleBarWidth = FMin(pCanvas->MeasureText(pFont, FontSize, Caption) + 48, Size.x);

		if (Data)
			pSkin->PaintTileH(pCanvas, m_SkinPart_TitleBarActive, ivec2(0, 0), TitleBarWidth);
		else
			pSkin->PaintTileH(pCanvas, m_SkinPart_TitleBar, ivec2(0, 0), TitleBarWidth);

		// Paint text
		ivec2 TextPosition = m_CaptionOffset;
		pCanvas->PaintText(pFont, TextPosition, F_COLOR_BLACK, Caption, FontSize);
	}

	// Paint form
	{
		ivec2 FormOffset(0, m_SkinPart_TitleBar.GetHeight());
		pSkin->PaintTile(pCanvas, m_SkinPart_Form, FormOffset, Size - FormOffset);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_Window
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Window::CGTK_Window()
{
	m_Caption		= "";
	m_State			= STATE_DEFAULT;
	m_MinSize		= ivec2(100, 100);
	m_DrawBuffer	= -1;
	m_Styles		|= STYLE_MOVABLE | STYLE_RESIZABLE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::Initialize()
{
	m_pLook = CGTK_WindowLook_Standard::Create(m_pSkin);
	CGTK_WindowLook_Standard *pLook = static_cast<CGTK_WindowLook_Standard*>(m_pLook);

	SetMargin(pLook->m_SkinPart_Form.GetBorderSize() + ivec2(0, pLook->m_SkinPart_TitleBar.GetHeight()));

	if (HasStyle(STYLE_CENTERED))
	{
		const ivec2 &ParentSize = m_pSystem->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::SetProperties(const FRegistry<> &Reg)
{
	const char *ppFlagTbl[] = { "centered", "movable", "resizable", 0x0 };

	CGTK_Element::SetProperties(Reg);

	Reg.GetValue("Caption", m_Caption);
	Reg.GetValue("Margin", m_Margin);
	Reg.GetValue("MinSize", m_MinSize);
	Reg.ParseFlags("Flags", m_Styles, ppFlagTbl, STYLE_EXTENDED_BIT);

	if (HasStyle(STYLE_CENTERED))
	{
		const ivec2 &ParentSize = m_pSystem->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::OnPaint(FCanvas* pCanvas)
{
	if (!HasStyle(STYLE_NO_DRAW))
	{
		m_pLook->Draw(pCanvas, m_pSkin, this, IsTopElement());
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::OnMouseLeave(const CMouse &)
{
	m_State = STATE_DEFAULT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Window::OnMouseClick(const CMouse &Mouse, int Button)
{
	ivec2 MousePosition = Mouse.GetCursorPosition();

	if (Button == MOUSEBUTTON_LEFT)
	{
		ivec2 ResizeBorder = m_Position + m_Size - ivec2(16, 16);

		if (MousePosition.x >= ResizeBorder.x && MousePosition.y >= ResizeBorder.y)
		{
			if (HasStyle(STYLE_RESIZABLE))
				m_State = STATE_RESIZING;
		}
		else if (HasStyle(STYLE_MOVABLE))
		{
			m_State = STATE_MOVING;
		}
	}
	else if (Button == MOUSEBUTTON_MIDDLE)
	{
		if (MousePosition.y < m_Position.y + m_Margin.y)
			Close();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Window::OnMouseRelease(const CMouse &, int Button)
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
bool CGTK_Window::OnMouseMove(const CMouse &Mouse)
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
			int x = FMax(m_Size.x + MouseMovement.x, m_MinSize.x);
			int y = FMax(m_Size.y + MouseMovement.y, m_MinSize.y);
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
void CGTK_Window::Close()
{
	Signal_OnClose(CGTK_ButtonEvent_Click(m_This.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::SetSize(const ivec2 &Size)
{
	CGTK_Element::SetSize(Size);

	if (m_State != STATE_RESIZING)
		CreateDrawBuffer();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateDrawBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Window::CreateDrawBuffer()
{
	//if (m_DrawBuffer != -1)
	//	pCanvas->DestroyDrawBuffer(m_DrawBuffer);

	//m_DrawBuffer = pCanvas->CreateDrawBuffer(m_Size);
}
