// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guilevelcontrol.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CLevelControl);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CLevelControl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CLevelControl::CLevelControl()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CLevelControl::Initialize()
{
	ivec4 ImageRect;
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("LevelControl");
	Container.GetValue("Coords", ImageRect);

	m_Image = CSkin::CSkinPart(ImageRect);
	m_Size.x = m_Image.GetWidth();
	m_Size.y = m_Image.GetHeight();

	m_CurValue = 128;
	m_MaxValue = 255;
	m_ButtonStatus = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CLevelControl::Draw()
{
	m_pSkin->Draw(m_pCanvas, m_Image, m_Position);
//	m_pSkin->DrawElement(m_pElement, 0, m_Position);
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

	// Draw text
	int tx = m_Position.x + m_Size.x / 2 - m_pSkin->GetFont(FNT_DEFAULT).GetTextWidth(m_Text) / 2;
	int ty = m_Position.y + m_Size.y;

	//m_pSkin->GetFont(FNT_DEFAULT).Print(tx, ty, m_pText);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CLevelControl::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		m_pSystem->LockElement(m_This.Lock());
		m_ButtonStatus = 1;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CLevelControl::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	m_pSystem->UnlockElement();

	if (Button == NInputKit::MB_LEFT)
		m_ButtonStatus = 0;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CLevelControl::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	if (m_ButtonStatus)
		m_CurValue = Clamp(m_CurValue - Mouse.GetMovement().y, 0, m_MaxValue);

	return true;
}
