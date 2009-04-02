// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guiscrollbar.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CVerticalScrollBar);
FW_RTC_REGISTER(CHorizontalScrollBar);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CScrollBar::CScrollBar()
{
	m_Value = 0;
	m_MaxValue = 0;
	m_ScrollUnit = UNIT_VALUE;
	m_ScrollChange = 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CScrollBar::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	bool bUsePercent = false;

	p.GetValue("CurValue", m_Value);
	p.GetValue("MaxValue", m_MaxValue);
	p.GetValue("ScrollChange", m_ScrollChange);
	p.GetValue("UsePercentScrollUnit", bUsePercent);

	if (bUsePercent)
		m_ScrollUnit = UNIT_PERCENT;
	else
		m_ScrollUnit = UNIT_VALUE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Scroll
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CScrollBar::Scroll(int nSteps)
{
	if (m_ScrollUnit == UNIT_VALUE)
		SetValue(m_Value + nSteps * m_ScrollChange);
	else if (m_ScrollUnit == UNIT_PERCENT)
		SetValue(m_Value + nSteps * m_MaxValue * m_ScrollChange / 100);
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHorizontalScrollBar::CHorizontalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHorizontalScrollBar::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("HorizontalScrollBar");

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

	m_LeftButtonUpImage = CSkin::CImage(LeftButtonUp);
	m_LeftButtonDownImage = CSkin::CImage(LeftButtonDown);
	m_RightButtonUpImage = CSkin::CImage(RightButtonUp);
	m_RightButtonDownImage = CSkin::CImage(RightButtonDown);
	m_SliderUpImage = CSkin::CImage(SliderUp);
	m_SliderDownImage = CSkin::CImage(SliderDown);
	m_FillImage = CSkin::CImage(Fill);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHorizontalScrollBar::SetProperties(const CPropertyContainer &p)
{
	CScrollBar::SetProperties(p);

	m_Size.y = m_FillImage.GetHeight();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CHorizontalScrollBar::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int LeftButtonWidth = m_LeftButtonUpImage.GetWidth();
	const int RightButtonWidth = m_RightButtonUpImage.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;
	const int SliderWidth = m_SliderUpImage.GetWidth();

	const int w = m_Size.x - 2*ButtonsWidth - SliderWidth;
	const int half = w / (m_MaxValue * 2);

	return Clamp(m_MaxValue * (p - ButtonsWidth - SliderWidth/2 + half) / w, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHorizontalScrollBar::Draw()
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int LeftButtonWidth = m_LeftButtonUpImage.GetWidth();
	const int RightButtonWidth = m_RightButtonUpImage.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	m_LeftButtonUpImage.Draw(m_pRenderAdapter, ivec2(0, 0));
	m_RightButtonUpImage.Draw(m_pRenderAdapter, ivec2(LeftButtonWidth, 0));
	m_LeftButtonUpImage.Draw(m_pRenderAdapter, ivec2(m_Size.x - ButtonsWidth, 0));
	m_RightButtonUpImage.Draw(m_pRenderAdapter, ivec2(m_Size.x - RightButtonWidth, 0));

	m_FillImage.DrawTiledH(m_pRenderAdapter, ivec2(ButtonsWidth, 0), m_Size.x - 2*ButtonsWidth);

	int x = ButtonsWidth;

	if (m_MaxValue > 0)
	{
		int w = m_Size.x - 2 * ButtonsWidth - m_SliderUpImage.GetWidth();
		x += w * m_Value / m_MaxValue;
	}

	m_SliderUpImage.Draw(m_pRenderAdapter, ivec2(x, 0));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_LEFT:
			m_LeftButtonDownImage.Draw(m_pRenderAdapter, ivec2(0, 0));
			break;
		case BUTTON_FIRST_RIGHT:
			m_RightButtonDownImage.Draw(m_pRenderAdapter, ivec2(LeftButtonWidth, 0));
			break;
		case BUTTON_SECOND_LEFT:
			m_LeftButtonDownImage.Draw(m_pRenderAdapter, ivec2(m_Size.x - ButtonsWidth, 0));
			break;
		case BUTTON_SECOND_RIGHT:
			m_RightButtonDownImage.Draw(m_pRenderAdapter, ivec2(m_Size.x - RightButtonWidth, 0));
			break;
		case BUTTON_SLIDER:
			m_SliderDownImage.Draw(m_pRenderAdapter, ivec2(x, 0));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CHorizontalScrollBar::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button != NInputKit::MB_LEFT)
		return true;

	const int LeftButtonWidth = m_LeftButtonUpImage.GetWidth();
	const int RightButtonWidth = m_RightButtonUpImage.GetWidth();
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

		m_pSystem->LockElement(m_WeakThis.Lock());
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CHorizontalScrollBar::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	if (m_PressedButton != BUTTON_SLIDER)
		return true;

	ivec2 AbsolutePosition = GetAbsolutePosition();

	m_Value = GetValueFromPoint(Mouse.GetCursorPosition().x - AbsolutePosition.x);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseUp
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CHorizontalScrollBar::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	if (Button != NInputKit::MB_LEFT)
		return true;

	m_PressedButton = BUTTON_NONE;
	
	m_pSystem->UnlockElement();
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHorizontalScrollBar::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHorizontalScrollBar::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVerticalScrollBar::CVerticalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVerticalScrollBar::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("VerticalScrollBar");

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

	m_UpButtonUpImage = CSkin::CImage(UpButtonUp);
	m_UpButtonDownImage = CSkin::CImage(UpButtonDown);
	m_DownButtonUpImage = CSkin::CImage(DownButtonUp);
	m_DownButtonDownImage = CSkin::CImage(DownButtonDown);
	m_SliderUpImage = CSkin::CImage(SliderUp);
	m_SliderDownImage = CSkin::CImage(SliderDown);
	m_FillImage = CSkin::CImage(Fill);

	m_Size.x = m_FillImage.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVerticalScrollBar::SetProperties(const CPropertyContainer &p)
{
	CScrollBar::SetProperties(p);

	m_Size.x = m_FillImage.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CVerticalScrollBar::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int UpButtonHeight = m_UpButtonUpImage.GetHeight();
	const int DownButtonHeight = m_DownButtonUpImage.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;
	const int SliderHeight = m_SliderUpImage.GetHeight();

	const int h = m_Size.y - 2*ButtonsHeight - SliderHeight;
	const int half = h / (m_MaxValue * 2);

	return Clamp(m_MaxValue * (p - ButtonsHeight - SliderHeight/2 + half) / h, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVerticalScrollBar::Draw()
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int UpButtonHeight = m_UpButtonUpImage.GetHeight();
	const int DownButtonHeight = m_DownButtonUpImage.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	m_UpButtonUpImage.Draw(m_pRenderAdapter, ivec2(0, 0));
	m_DownButtonUpImage.Draw(m_pRenderAdapter, ivec2(0, UpButtonHeight));
	m_UpButtonUpImage.Draw(m_pRenderAdapter, ivec2(0, m_Size.y - ButtonsHeight));
	m_DownButtonUpImage.Draw(m_pRenderAdapter, ivec2(0, m_Size.y - DownButtonHeight));

	m_FillImage.DrawTiledV(m_pRenderAdapter, ivec2(0, ButtonsHeight), m_Size.y - 2*ButtonsHeight);

	int y = ButtonsHeight;

	if (m_MaxValue > 0)
	{
		int h = m_Size.y - 2 * ButtonsHeight - m_SliderUpImage.GetHeight();
		y += h * m_Value / m_MaxValue;
	}

	m_SliderUpImage.Draw(m_pRenderAdapter, ivec2(0, y));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_UP:
			m_UpButtonDownImage.Draw(m_pRenderAdapter, ivec2(0, 0));
			break;
		case BUTTON_FIRST_DOWN:
			m_DownButtonDownImage.Draw(m_pRenderAdapter, ivec2(0, UpButtonHeight));
			break;
		case BUTTON_SECOND_UP:
			m_UpButtonDownImage.Draw(m_pRenderAdapter, ivec2(0, m_Size.y - ButtonsHeight));
			break;
		case BUTTON_SECOND_DOWN:
			m_DownButtonDownImage.Draw(m_pRenderAdapter, ivec2(0, m_Size.y - DownButtonHeight));
			break;
		case BUTTON_SLIDER:
			m_SliderDownImage.Draw(m_pRenderAdapter, ivec2(0, y));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CVerticalScrollBar::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button != 0)
		return true;

	const int UpButtonHeight = m_UpButtonUpImage.GetHeight();
	const int DownButtonHeight = m_DownButtonUpImage.GetHeight();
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

		m_pSystem->LockElement(m_WeakThis.Lock());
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
// Function:	OnMouseUp
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CVerticalScrollBar::OnMouseUp(const NInputKit::CMouseController &, int Button)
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CVerticalScrollBar::OnMouseMove(const NInputKit::CMouseController &Mouse)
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVerticalScrollBar::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVerticalScrollBar::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, false);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CScrollBar::SetValue(int Value)
{
	m_Value = Clamp(Value, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMaxValue
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CScrollBar::SetMaxValue(int MaxValue)
{
	m_MaxValue = Max(MaxValue, 0);
	m_Value = Clamp(m_Value, 0, m_MaxValue);
}
