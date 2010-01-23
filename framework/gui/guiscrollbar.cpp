// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "guiscrollbar.h"

using namespace NFramework;


F_CLASS_REGISTER(CGTK_VerticalScrollBar);
F_CLASS_REGISTER(CGTK_HorizontalScrollBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_ScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ScrollBar::CGTK_ScrollBar()
{
	m_Value = 0;
	m_MaxValue = 0;
	m_ScrollUnit = UNIT_VALUE;
	m_ScrollChange = 16;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ScrollBar::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	bool bUsePercent = false;

	Reg.GetValue("CurValue", m_Value);
	Reg.GetValue("MaxValue", m_MaxValue);
	Reg.GetValue("ScrollChange", m_ScrollChange);
	Reg.GetValue("UsePercentScrollUnit", bUsePercent);

	if (bUsePercent)
		m_ScrollUnit = UNIT_PERCENT;
	else
		m_ScrollUnit = UNIT_VALUE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Scroll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ScrollBar::Scroll(int nSteps)
{
	if (m_ScrollUnit == UNIT_VALUE)
		SetValue(m_Value + nSteps * m_ScrollChange);
	else if (m_ScrollUnit == UNIT_PERCENT)
		SetValue(m_Value + nSteps * m_MaxValue * m_ScrollChange / 100);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_HorizontalScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_HorizontalScrollBar::CGTK_HorizontalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_HorizontalScrollBar::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("HorizontalScrollBar");

	ivec4 LeftButtonUp;
	ivec4 LeftButtonDown;
	ivec4 RightButtonUp;
	ivec4 RightButtonDown;
	ivec4 SliderUp;
	ivec4 SliderDown;
	ivec4 Fill;

	Container.GetValue("LeftButtonUp", LeftButtonUp);
	Container.GetValue("LeftButtonDown", LeftButtonDown);
	Container.GetValue("RightButtonUp", RightButtonUp);
	Container.GetValue("RightButtonDown", RightButtonDown);
	Container.GetValue("SliderUp", SliderUp);
	Container.GetValue("SliderDown", SliderDown);
	Container.GetValue("Fill", Fill);

	m_SkinPart_LeftButtonUp = CGTK_SkinPart(LeftButtonUp);
	m_SkinPart_LeftButtonDown = CGTK_SkinPart(LeftButtonDown);
	m_SkinPart_RightButtonUp = CGTK_SkinPart(RightButtonUp);
	m_SkinPart_RightButtonDown = CGTK_SkinPart(RightButtonDown);
	m_SkinPart_SliderUp = CGTK_SkinPart(SliderUp);
	m_SkinPart_SliderDown = CGTK_SkinPart(SliderDown);
	m_SkinPart_Fill = CGTK_SkinPart(Fill);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_HorizontalScrollBar::SetProperties(const CRegistry &Reg)
{
	CGTK_ScrollBar::SetProperties(Reg);

	m_Size.y = m_SkinPart_Fill.GetHeight();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CGTK_HorizontalScrollBar::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;
	const int SliderWidth = m_SkinPart_SliderUp.GetWidth();

	const int w = m_Size.x - 2*ButtonsWidth - SliderWidth;
	const int half = w / (m_MaxValue * 2);

	return Clamp(m_MaxValue * (p - ButtonsWidth - SliderWidth/2 + half) / w, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_HorizontalScrollBar::Draw()
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	m_pSkin->Draw(m_pCanvas, m_SkinPart_LeftButtonUp, ivec2(0, 0));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_RightButtonUp, ivec2(LeftButtonWidth, 0));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_LeftButtonUp, ivec2(m_Size.x - ButtonsWidth, 0));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_RightButtonUp, ivec2(m_Size.x - RightButtonWidth, 0));

	m_pSkin->DrawTiledH(m_pCanvas, m_SkinPart_Fill, ivec2(ButtonsWidth, 0), m_Size.x - 2*ButtonsWidth);

	int x = ButtonsWidth;

	if (m_MaxValue > 0)
	{
		int w = m_Size.x - 2 * ButtonsWidth - m_SkinPart_SliderUp.GetWidth();
		x += w * m_Value / m_MaxValue;
	}

	m_pSkin->Draw(m_pCanvas, m_SkinPart_SliderUp, ivec2(x, 0));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_LEFT:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_LeftButtonDown, ivec2(0, 0));
			break;
		case BUTTON_FIRST_RIGHT:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_RightButtonDown, ivec2(LeftButtonWidth, 0));
			break;
		case BUTTON_SECOND_LEFT:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_LeftButtonDown, ivec2(m_Size.x - ButtonsWidth, 0));
			break;
		case BUTTON_SECOND_RIGHT:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_RightButtonDown, ivec2(m_Size.x - RightButtonWidth, 0));
			break;
		case BUTTON_SLIDER:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_SliderDown, ivec2(x, 0));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_HorizontalScrollBar::OnMouseClick(const CMouse &Mouse, int Button)
{
	if (Button != MOUSEBUTTON_LEFT)
		return true;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	ivec2 AbsolutePosition = GetAbsolutePosition();
	ivec2 MousePosition = Mouse.GetCursorPosition();
	int x = MousePosition.x - AbsolutePosition.x;

	if (x < LeftButtonWidth)
	{
		m_PressedButton = BUTTON_FIRST_LEFT;

		if (m_Value > 0)
			Scroll(-1);
	}
	else if (x < ButtonsWidth)
	{
		m_PressedButton = BUTTON_FIRST_RIGHT;

		if (m_Value < m_MaxValue)
			Scroll(1);
	}
	else if (x < m_Size.x - ButtonsWidth)
	{
		m_PressedButton = BUTTON_SLIDER;
		m_Value = GetValueFromPoint(MousePosition.x - AbsolutePosition.x);

		m_pSystem->LockElement(m_This.Lock());
		//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, true);
	}
	else if (x < m_Size.x - RightButtonWidth)
	{
		m_PressedButton = BUTTON_SECOND_LEFT;

		if (m_Value > 0)
			Scroll(-1);
	}
	else if (x < m_Size.x)
	{
		m_PressedButton = BUTTON_SECOND_RIGHT;

		if (m_Value < m_MaxValue)
			Scroll(1);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_HorizontalScrollBar::OnMouseMove(const CMouse &Mouse)
{
	if (m_PressedButton != BUTTON_SLIDER)
		return true;

	ivec2 AbsolutePosition = GetAbsolutePosition();

	m_Value = GetValueFromPoint(Mouse.GetCursorPosition().x - AbsolutePosition.x);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_HorizontalScrollBar::OnMouseRelease(const CMouse &, int Button)
{
	if (Button != MOUSEBUTTON_LEFT)
		return true;

	m_PressedButton = BUTTON_NONE;
	
	m_pSystem->UnlockElement();
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_HorizontalScrollBar::OnMouseEnter(const CMouse &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_HorizontalScrollBar::OnMouseLeave(const CMouse &)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_VerticalScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_VerticalScrollBar::CGTK_VerticalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_VerticalScrollBar::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("VerticalScrollBar");

	ivec4 UpButtonUp;
	ivec4 UpButtonDown;
	ivec4 DownButtonUp;
	ivec4 DownButtonDown;
	ivec4 SliderUp;
	ivec4 SliderDown;
	ivec4 Fill;

	Container.GetValue("UpButtonUp", UpButtonUp);
	Container.GetValue("UpButtonDown", UpButtonDown);
	Container.GetValue("DownButtonUp", DownButtonUp);
	Container.GetValue("DownButtonDown", DownButtonDown);
	Container.GetValue("SliderUp", SliderUp);
	Container.GetValue("SliderDown", SliderDown);
	Container.GetValue("Fill", Fill);

	m_SkinPart_UpButtonUp = CGTK_SkinPart(UpButtonUp);
	m_SkinPart_UpButtonDown = CGTK_SkinPart(UpButtonDown);
	m_SkinPart_DownButtonUp = CGTK_SkinPart(DownButtonUp);
	m_SkinPart_DownButtonDown = CGTK_SkinPart(DownButtonDown);
	m_SkinPart_SliderUp = CGTK_SkinPart(SliderUp);
	m_SkinPart_SliderDown = CGTK_SkinPart(SliderDown);
	m_SkinPart_Fill = CGTK_SkinPart(Fill);

	m_Size.x = m_SkinPart_Fill.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_VerticalScrollBar::SetProperties(const CRegistry &Reg)
{
	CGTK_ScrollBar::SetProperties(Reg);

	m_Size.x = m_SkinPart_Fill.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CGTK_VerticalScrollBar::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;
	const int SliderHeight = m_SkinPart_SliderUp.GetHeight();

	const int h = m_Size.y - 2*ButtonsHeight - SliderHeight;
	const int half = h / (m_MaxValue * 2);

	return Clamp(m_MaxValue * (p - ButtonsHeight - SliderHeight/2 + half) / h, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_VerticalScrollBar::Draw()
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	m_pSkin->Draw(m_pCanvas, m_SkinPart_UpButtonUp, ivec2(0, 0));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_DownButtonUp, ivec2(0, UpButtonHeight));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_UpButtonUp, ivec2(0, m_Size.y - ButtonsHeight));
	m_pSkin->Draw(m_pCanvas, m_SkinPart_DownButtonUp, ivec2(0, m_Size.y - DownButtonHeight));

	m_pSkin->DrawTiledV(m_pCanvas, m_SkinPart_Fill, ivec2(0, ButtonsHeight), m_Size.y - 2*ButtonsHeight);

	int y = ButtonsHeight;

	if (m_MaxValue > 0)
	{
		int h = m_Size.y - 2 * ButtonsHeight - m_SkinPart_SliderUp.GetHeight();
		y += h * m_Value / m_MaxValue;
	}

	m_pSkin->Draw(m_pCanvas, m_SkinPart_SliderUp, ivec2(0, y));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_UP:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_UpButtonDown, ivec2(0, 0));
			break;
		case BUTTON_FIRST_DOWN:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_DownButtonDown,  ivec2(0, UpButtonHeight));
			break;
		case BUTTON_SECOND_UP:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_UpButtonDown, ivec2(0, m_Size.y - ButtonsHeight));
			break;
		case BUTTON_SECOND_DOWN:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_DownButtonDown, ivec2(0, m_Size.y - DownButtonHeight));
			break;
		case BUTTON_SLIDER:
			m_pSkin->Draw(m_pCanvas, m_SkinPart_SliderDown, ivec2(0, y));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_VerticalScrollBar::OnMouseClick(const CMouse &Mouse, int Button)
{
	if (Button != 0)
		return true;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	ivec2 AbsolutePosition = GetAbsolutePosition();
	ivec2 MousePosition = Mouse.GetCursorPosition();
	int y = MousePosition.y - AbsolutePosition.y;

	if (y < UpButtonHeight)
	{
		m_PressedButton = BUTTON_FIRST_UP;

		if (m_Value > 0)
			Scroll(-1);
	}
	else if (y < ButtonsHeight)
	{
		m_PressedButton = BUTTON_FIRST_DOWN;

		if (m_Value < m_MaxValue)
			Scroll(1);
	}
	else if (y < m_Size.y - ButtonsHeight)
	{
		m_PressedButton = BUTTON_SLIDER;
		m_Value = GetValueFromPoint(MousePosition.y - AbsolutePosition.y);

		m_pSystem->LockElement(m_This.Lock());
		//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, true);
	}
	else if (y < m_Size.y - DownButtonHeight)
	{
		m_PressedButton = BUTTON_SECOND_UP;

		if (m_Value > 0)
			Scroll(-1);
	}
	else if (y < m_Size.y)
	{
		m_PressedButton = BUTTON_SECOND_DOWN;

		if (m_Value < m_MaxValue)
			Scroll(1);
	}

	//PostEvent(CSystem::EVENT_CHANGE, m_CurValue);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_VerticalScrollBar::OnMouseRelease(const CMouse &, int Button)
{
	if (Button != 0)
		return true;

	m_PressedButton = BUTTON_NONE;

	m_pSystem->UnlockElement();
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, false);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_VerticalScrollBar::OnMouseMove(const CMouse &Mouse)
{
	if (m_PressedButton != 5)
		return true;

	ivec2 AbsolutePosition = GetAbsolutePosition();

	m_Value = GetValueFromPoint(Mouse.GetCursorPosition().y - AbsolutePosition.y);
	//PostEvent(CSystem::EVENT_CHANGE, m_CurValue);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_VerticalScrollBar::OnMouseEnter(const CMouse &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_VerticalScrollBar::OnMouseLeave(const CMouse &)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, false);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ScrollBar::SetValue(int Value)
{
	m_Value = Clamp(Value, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMaxValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_ScrollBar::SetMaxValue(int MaxValue)
{
	m_MaxValue = Max(MaxValue, 0);
	m_Value = Clamp(m_Value, 0, m_MaxValue);
}
