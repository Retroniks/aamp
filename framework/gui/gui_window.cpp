// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_window.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/adt/string.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_button.h"
#include "gui_window.h"
#include "gui_skin.h"

F_CLASS_REGISTER(FGUIWindow);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIWindowLook_Standard::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIWindowLook_Standard> Look;

	if (!Look)
	{
		Look.Reset(FNew FGUIWindowLook_Standard);

		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("WINDOW");

		ivec4 Form;
		ivec4 TitleBar;
		ivec4 TitleBarActive;
		ivec2 TitleBarBorder;
		ivec2 FormMargin;

		Properties.GetValue("FORM", Form);
		Properties.GetValue("TITLEBAR", TitleBar);
		Properties.GetValue("TITLEBARACTIVE", TitleBarActive);
		Properties.GetValue("TITLEBARBORDER", TitleBarBorder);
		Properties.GetValue("FORMMARGIN", FormMargin);
		Properties.GetValue("CAPTIONOFFSET", Look->m_CaptionOffset);

		Look->m_SkinPart_Form = FGUISkinPart(Form, FormMargin);
		Look->m_SkinPart_TitleBar = FGUISkinPart(TitleBar, TitleBarBorder);
		Look->m_SkinPart_TitleBarActive = FGUISkinPart(TitleBarActive, TitleBarBorder);
	}

	return Look;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindowLook_Standard::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, FGUIElement* pElement, uint32 Data)
{
	FGUIWindow* pWnd = static_cast<FGUIWindow*>(pElement);

	ivec2 Size = pWnd->GetSize();
	const FString& Caption = pWnd->GetCaption();

	// Paint form
	{
		ivec2 FormOffset(0, m_SkinPart_TitleBar.GetHeight());
		pSkin->PaintTile(pCanvas, m_SkinPart_Form, FGUIRect::SizeConstruct(FormOffset, Size - FormOffset));
	}

	//// Paint title bar
	//{
	//	int FontSize = pElement->GetDefaultFontSize();
	//	FFont* pFont = pSkin->GetFont(F_GUI_FONT_DEFAULT);

	//	int TitleBarWidth = FMin(pCanvas->MeasureText(pFont, FontSize, Caption) + 48, Size.x);

	//	if (Data)
	//		pSkin->PaintTileH(pCanvas, m_SkinPart_TitleBarActive, FCanvasRect::SizeConstruct(0, 0, TitleBarWidth, 0));
	//	else
	//		pSkin->PaintTileH(pCanvas, m_SkinPart_TitleBar, FCanvasRect::SizeConstruct(0, 0, TitleBarWidth, 0));

	//	// Paint text
	//	pCanvas->PaintText(GetCaptionRect(pElement), Caption, pFont, FontSize, F_COLOR_BLACK, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
	//}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCaptionRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRect FGUIWindowLook_Standard::GetCaptionRect(FGUIElement* pElement) const
{
	return FGUIRect(0, 0, pElement->GetSize().x, m_SkinPart_TitleBar.GetHeight());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIWindow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIWindow::FGUIWindow()
{
	m_Caption		= "";
	m_State			= STATE_DEFAULT;
	m_MinSize		= ivec2(100, 100);
	m_DrawBuffer	= -1;
	m_Styles		|= STYLE_MOVABLE | STYLE_RESIZABLE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	m_pLook = FGUIWindowLook_Standard::Create(m_pSkin);
	FGUIWindowLook_Standard* pLook = static_cast<FGUIWindowLook_Standard*>(m_pLook);

	SetPadding(pLook->m_SkinPart_Form.GetPadding() + ivec2(0, pLook->m_SkinPart_TitleBar.GetHeight()));

	if (HasStyle(STYLE_CENTERED))
	{
		const ivec2& ParentSize = m_pRoot->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::OnProperties(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagStrings[] = { "centered", "movable", "resizable", nullptr };

	FGUIElement::OnProperties(Properties);

	Properties.GetValue("CAPTION", m_Caption);
	Properties.GetValue("MARGIN", m_Padding);
	Properties.GetValue("MINSIZE", m_MinSize);
	Properties.ParseFlags("FLAGS", ppFlagStrings, m_Styles, STYLE_EXTENDED_BIT);

	if (HasStyle(STYLE_CENTERED))
	{
		const ivec2& ParentSize = m_pRoot->GetRoot()->GetSize();
		m_Position = ParentSize / 2 - m_Size / 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::OnPaint(FCanvas* pCanvas)
{
	if (!HasStyle(STYLE_NO_DRAW))
	{
		m_pLook->OnPaint(pCanvas, m_pSkin, this, IsTopElement());
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::OnMouseLeave(const FInputState&)
{
	m_State = STATE_DEFAULT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIWindow::OnMouseClick(const FInputState& InputState, int Button)
{
	ivec2 MousePosition = InputState.GetMousePosition();

	if (Button == F_INPUT_MOUSE_0)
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
	else if (Button == F_INPUT_MOUSE_2)
	{
		if (MousePosition.y < m_Position.y + m_Padding.y)
			Close();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIWindow::OnMouseRelease(const FInputState&, int Button)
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
bool FGUIWindow::OnMouseMove(const FInputState& InputState)
{
	ivec2 MouseMovement = InputState.GetMouseMovement();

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
void FGUIWindow::Close()
{
	m_Signal_OnClose(FGUIButtonEvent_Click(GetThis(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::SetSize(const ivec2& Size)
{
	FGUIElement::SetSize(Size);

	if (m_State != STATE_RESIZING)
		CreateDrawBuffer();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateDrawBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIWindow::CreateDrawBuffer()
{
	//if (m_DrawBuffer != -1)
	//	pCanvas->DestroyDrawBuffer(m_DrawBuffer);

	//m_DrawBuffer = pCanvas->CreateDrawBuffer(m_Size);
}
