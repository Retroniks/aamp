// ----------------------------------------------------------------
// File: levelcontrol.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputkit.h>
#include <framework/opengl/opengl.h>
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
CLevelControl::CLevelControl(const int8 *pText, int x, int y)
{
	m_Position.x = x;
	m_Position.y = y;
	m_pText = pText;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CLevelControl::Prepare()
{
	m_pComponent = m_pGUI->GetSkin()->GetComponent("levelcontrol");

	m_CurValue = 128;
	m_MaxValue = 255;
	m_ButtonStatus = 0;

	if (m_pComponent)
	{
		m_Size.x = m_pComponent->GetWidth();
		m_Size.y = m_pComponent->GetHeight();
	}
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CLevelControl::Draw(const CSkin &Skin)
{
	Skin.DrawComponent(m_pComponent, 0, m_Position);

	int x0 = m_Position.x + m_Size.x/2;
	int y0 = m_Position.y + m_Size.y/2;

	NOpenGL::PushTransform();
	NOpenGL::Translate((fp32)x0, (fp32)y0, 0);
	NOpenGL::Rotate(fp32(45 + 270*m_CurValue / m_MaxValue), 0, 0, 1);

	NOpenGL::SetColor(0, 0, 0);
	NOpenGL::SetLineWidth(2);
	NOpenGL::SetTextureRect(false);

	NOpenGL::QuickDrawLine(0, 0, 0, 8);

	NOpenGL::SetTextureRect(true);
	NOpenGL::SetLineWidth(1);
	NOpenGL::SetColor(255, 255, 255);
	NOpenGL::PopTransform();
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CLevelControl::DrawText(const CSkin &Skin)
{
	NOpenGL::SetColor(m_TextColor);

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

	m_pGUI->RaiseFlag(CGUI::FLAG_LOCK_MOUSE_X | CGUI::FLAG_LOCK_MOUSE_Y);
	m_ButtonStatus = 1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CLevelControl::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_pGUI->ClearFlag(CGUI::FLAG_LOCK_MOUSE_X | CGUI::FLAG_LOCK_MOUSE_Y);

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
void CLevelControl::OnMouseMove(const ivec2 &)
{
	if (m_ButtonStatus)
		m_CurValue = Clamp(m_CurValue - CInputKit::GetInstance().GetMouse().GetMovementY(), 0, m_MaxValue);
}
