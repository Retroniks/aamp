// ----------------------------------------------------------------
// File: guilevelcontrol.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "components.h"

using namespace NFramework;

REGISTER_CLASS(CGuiLevelControl);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiLevelControl::CGuiLevelControl()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiLevelControl::CGuiLevelControl(const char *pText, int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiLevelControl::Initialize(const CGuiSkin &Skin)
{
	ivec4 ImageRect;
	const CPropertyContainer &Container = Skin.GetElementContainer("LevelControl");
	Container.GetValue("Coords", ImageRect);

	m_Image = CGuiSkin::CImage(ImageRect);
	m_Size.x = m_Image.GetWidth();
	m_Size.y = m_Image.GetHeight();

	m_CurValue = 128;
	m_MaxValue = 255;
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiLevelControl::Draw(const CGuiSkin &Skin)
{
	m_Image.Draw(m_pRenderAdapter, m_Position);
//	Skin.DrawElement(m_pElement, 0, m_Position);
//
//	int x0 = m_Position.x + m_Size.x/2;
//	int y0 = m_Position.y + m_Size.y/2;
//
//	NGraphics::PushTransform();
//	NGraphics::Translate((fp32)x0, (fp32)y0, 0);
//	NGraphics::Rotate(fp32(45 + 270*m_CurValue / m_MaxValue), 0, 0, 1);
//
//	NGraphics::SetLineWidth(2);
//	NGraphics::SetTextureRect(false);
//
//	NGraphics::QuickDrawLine(0, 0, 0, 8);
//
//	NGraphics::SetTextureRect(true);
//	NGraphics::SetLineWidth(1);
//	NGraphics::PopTransform();
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiLevelControl::DrawText(const CGuiSkin &Skin)
{
	int tx = m_Position.x + m_Size.x / 2 - Skin.GetFont().GetStringWidth(m_pText) / 2;
	int ty = m_Position.y + m_Size.y;

	//Skin.GetFont().Print(tx, ty, m_pText);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiLevelControl::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_pGuiSystem->LockElement(m_WeakThis.Lock());
	m_ButtonStatus = 1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiLevelControl::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_pGuiSystem->UnlockElement();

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
void CGuiLevelControl::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_ButtonStatus)
		m_CurValue = Clamp(m_CurValue - MouseDelta.y, 0, m_MaxValue);
}
