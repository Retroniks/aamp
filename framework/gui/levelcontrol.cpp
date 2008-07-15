// ----------------------------------------------------------------
// File: levelcontrol.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------
#ifdef FIXME
#include <framework/graphics/graphicsdevice.h>
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLevelControl::CLevelControl()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLevelControl::CLevelControl(const char *pText, int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CLevelControl::Initialize(const CGuiSkin &Skin)
{
	m_pElement = Skin.GetElement("levelcontrol");

	m_CurValue = 128;
	m_MaxValue = 255;
	m_ButtonStatus = 0;

	if (m_pElement)
	{
		m_Size.x = m_pElement->GetWidth();
		m_Size.y = m_pElement->GetHeight();
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CLevelControl::Draw(const CGuiSkin &Skin)
{
//	Skin.DrawElement(m_pElement, 0, m_Position);
//
//	int x0 = m_Position.x + m_Size.x/2;
//	int y0 = m_Position.y + m_Size.y/2;
//
//	NGraphics::PushTransform();
//	NGraphics::Translate((fp32)x0, (fp32)y0, 0);
//	NGraphics::Rotate(fp32(45 + 270*m_CurValue / m_MaxValue), 0, 0, 1);
//
//	NGraphics::SetColor(0, 0, 0);
//	NGraphics::SetLineWidth(2);
//	NGraphics::SetTextureRect(false);
//
//	NGraphics::QuickDrawLine(0, 0, 0, 8);
//
//	NGraphics::SetTextureRect(true);
//	NGraphics::SetLineWidth(1);
//	NGraphics::SetColor(255, 255, 255);
//	NGraphics::PopTransform();
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CLevelControl::DrawText(const CGuiSkin &Skin)
{
	NGraphics::SetColor(m_TextColor);

	int tx = m_Position.x + m_Size.x / 2 - Skin.GetFont().GetStringWidth(m_pText) / 2;
	int ty = m_Position.y + m_Size.y;

	Skin.GetFont().Print(tx, ty, m_pText);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CLevelControl::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, true);
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, true);
	m_ButtonStatus = 1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CLevelControl::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, false);
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, false);

	if (Button != 0)
		return;

	if (m_ButtonStatus)
		PostEvent(0, 0);

	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CLevelControl::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_ButtonStatus)
		m_CurValue = Clamp(m_CurValue - MouseDelta.y, 0, m_MaxValue);
}
#endif