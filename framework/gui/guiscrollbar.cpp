// ----------------------------------------------------------------
// File: guiscrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guiscrollbar.h"

using namespace NFramework;

REGISTER_CLASS(CGuiVerticalScrollBar);
REGISTER_CLASS(CGuiHorizontalScrollBar);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiScrollBar::CGuiScrollBar()
{
	m_CurValue = 0;
	m_MaxValue = 0;
	m_ScrollUnit = UNIT_VALUE;
	m_ScrollChange = 1;
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiScrollBar::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	bool UsePercent = false;

	p.GetValue("CurValue", m_CurValue);
	p.GetValue("MaxValue", m_MaxValue);
	p.GetValue("ScrollChange", m_ScrollChange);
	p.GetValue("UsePercentScrollUnit", UsePercent);

	if (UsePercent)
		m_ScrollUnit = UNIT_PERCENT;
	else
		m_ScrollUnit = UNIT_VALUE;
}

// ----------------------------------------------------------------
// Name:		Scroll
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiScrollBar::Scroll(int Steps)
{
	if (m_ScrollUnit == UNIT_VALUE)
		SetCurValue(m_CurValue + Steps * m_ScrollChange);
	else if (m_ScrollUnit == UNIT_PERCENT)
		SetCurValue(m_CurValue + Steps * m_MaxValue * m_ScrollChange / 100);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiHorizontalScrollBar::CGuiHorizontalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("HorizontalScrollBar");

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

	m_LeftButtonUpImage = CGuiSkin::CImage(LeftButtonUp);
	m_LeftButtonDownImage = CGuiSkin::CImage(LeftButtonDown);
	m_RightButtonUpImage = CGuiSkin::CImage(RightButtonUp);
	m_RightButtonDownImage = CGuiSkin::CImage(RightButtonDown);
	m_SliderUpImage = CGuiSkin::CImage(SliderUp);
	m_SliderDownImage = CGuiSkin::CImage(SliderDown);
	m_FillImage = CGuiSkin::CImage(Fill);
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::SetProperties(const CPropertyContainer &p)
{
	CGuiScrollBar::SetProperties(p);

	m_Size.y = m_FillImage.GetHeight();
}

// ----------------------------------------------------------------
// Name:		GetValueFromPoint
// Description: None
// ----------------------------------------------------------------
int CGuiHorizontalScrollBar::GetValueFromPoint(int p)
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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::Draw(const CGuiSkin *pSkin)
{
	if (m_CurValue > m_MaxValue)
		m_CurValue = m_MaxValue;

	const int LeftButtonWidth = m_LeftButtonUpImage.GetWidth();
	const int RightButtonWidth = m_RightButtonUpImage.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	m_LeftButtonUpImage.Draw(m_pRenderAdapter, m_Position);
	m_RightButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(LeftButtonWidth, 0));
	m_LeftButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(m_Size.x - ButtonsWidth, 0));
	m_RightButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(m_Size.x - RightButtonWidth, 0));

	m_FillImage.DrawTiledH(m_pRenderAdapter, m_Position + ivec2(ButtonsWidth, 0), m_Size.x - 2*ButtonsWidth);

	int x = ButtonsWidth;

	if (m_MaxValue > 0)
	{
		int w = m_Size.x - 2 * ButtonsWidth - m_SliderUpImage.GetWidth();
		x += w * m_CurValue / m_MaxValue;
	}

	m_SliderUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(x, 0));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_LEFT:
			m_LeftButtonDownImage.Draw(m_pRenderAdapter, m_Position);
			break;
		case BUTTON_FIRST_RIGHT:
			m_RightButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(LeftButtonWidth, 0));
			break;
		case BUTTON_SECOND_LEFT:
			m_LeftButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(m_Size.x - ButtonsWidth, 0));
			break;
		case BUTTON_SECOND_RIGHT:
			m_RightButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(m_Size.x - RightButtonWidth, 0));
			break;
		case BUTTON_SLIDER:
			m_SliderDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(x, 0));
			break;
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CGuiHorizontalScrollBar::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != NInputKit::MB_LEFT)
		return true;

	const int LeftButtonWidth = m_LeftButtonUpImage.GetWidth();
	const int RightButtonWidth = m_RightButtonUpImage.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	ivec2 ScreenPosition = GetScreenPosition();
	int x = MousePosition.x - ScreenPosition.x;

	if (x < LeftButtonWidth)
	{
		m_PressedButton = BUTTON_FIRST_LEFT;

		if (m_CurValue > 0)
			Scroll(-1);
	}
	else if (x < ButtonsWidth)
	{
		m_PressedButton = BUTTON_FIRST_RIGHT;

		if (m_CurValue < m_MaxValue)
			Scroll(1);
	}
	else if (x < m_Size.x - ButtonsWidth)
	{
		m_PressedButton = BUTTON_SLIDER;
		m_CurValue = GetValueFromPoint(MousePosition.x - ScreenPosition.x);

		m_pGuiSystem->LockElement(m_WeakThis.Lock());
		//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, true);
	}
	else if (x < m_Size.x - RightButtonWidth)
	{
		m_PressedButton = BUTTON_SECOND_LEFT;

		if (m_CurValue > 0)
			Scroll(-1);
	}
	else if (x < m_Size.x)
	{
		m_PressedButton = BUTTON_SECOND_RIGHT;

		if (m_CurValue < m_MaxValue)
			Scroll(1);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool CGuiHorizontalScrollBar::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_PressedButton != BUTTON_SLIDER)
		return true;

	ivec2 ScreenPosition = GetScreenPosition();

	m_CurValue = GetValueFromPoint(MousePosition.x - ScreenPosition.x);

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CGuiHorizontalScrollBar::OnMouseUp(const ivec2 &_MousePosition, int Button)
{
	if (Button != NInputKit::MB_LEFT)
		return true;

	m_PressedButton = BUTTON_NONE;
	
	m_pGuiSystem->UnlockElement();
	//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, false);

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseLeave()
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, false);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiVerticalScrollBar::CGuiVerticalScrollBar()
{
	m_PressedButton = BUTTON_NONE;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiVerticalScrollBar::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("VerticalScrollBar");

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

	m_UpButtonUpImage = CGuiSkin::CImage(UpButtonUp);
	m_UpButtonDownImage = CGuiSkin::CImage(UpButtonDown);
	m_DownButtonUpImage = CGuiSkin::CImage(DownButtonUp);
	m_DownButtonDownImage = CGuiSkin::CImage(DownButtonDown);
	m_SliderUpImage = CGuiSkin::CImage(SliderUp);
	m_SliderDownImage = CGuiSkin::CImage(SliderDown);
	m_FillImage = CGuiSkin::CImage(Fill);

	m_Size.x = m_FillImage.GetWidth();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiVerticalScrollBar::SetProperties(const CPropertyContainer &p)
{
	CGuiScrollBar::SetProperties(p);

	m_Size.x = m_FillImage.GetWidth();
}

// ----------------------------------------------------------------
// Name:		GetValueFromPoint
// Description: None
// ----------------------------------------------------------------
int CGuiVerticalScrollBar::GetValueFromPoint(int p)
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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiVerticalScrollBar::Draw(const CGuiSkin *pSkin)
{
	if (m_CurValue > m_MaxValue)
		m_CurValue = m_MaxValue;

	const int UpButtonHeight = m_UpButtonUpImage.GetHeight();
	const int DownButtonHeight = m_DownButtonUpImage.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	m_UpButtonUpImage.Draw(m_pRenderAdapter, m_Position);
	m_DownButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, UpButtonHeight));
	m_UpButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, m_Size.y - ButtonsHeight));
	m_DownButtonUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, m_Size.y - DownButtonHeight));

	m_FillImage.DrawTiledV(m_pRenderAdapter, m_Position + ivec2(0, ButtonsHeight), m_Size.y - 2*ButtonsHeight);

	int y = ButtonsHeight;

	if (m_MaxValue > 0)
	{
		int h = m_Size.y - 2 * ButtonsHeight - m_SliderUpImage.GetHeight();
		y += h * m_CurValue / m_MaxValue;
	}

	m_SliderUpImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, y));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_UP:
			m_UpButtonDownImage.Draw(m_pRenderAdapter, m_Position);
			break;
		case BUTTON_FIRST_DOWN:
			m_DownButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, UpButtonHeight));
			break;
		case BUTTON_SECOND_UP:
			m_UpButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, m_Size.y - ButtonsHeight));
			break;
		case BUTTON_SECOND_DOWN:
			m_DownButtonDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, m_Size.y - DownButtonHeight));
			break;
		case BUTTON_SLIDER:
			m_SliderDownImage.Draw(m_pRenderAdapter, m_Position + ivec2(0, y));
			break;
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CGuiVerticalScrollBar::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return true;

	const int UpButtonHeight = m_UpButtonUpImage.GetHeight();
	const int DownButtonHeight = m_DownButtonUpImage.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	ivec2 ScreenPosition = GetScreenPosition();
	int y = MousePosition.y - ScreenPosition.y;

	if (y < UpButtonHeight)
	{
		m_PressedButton = BUTTON_FIRST_UP;

		if (m_CurValue > 0)
			Scroll(-1);
	}
	else if (y < ButtonsHeight)
	{
		m_PressedButton = BUTTON_FIRST_DOWN;

		if (m_CurValue < m_MaxValue)
			Scroll(1);
	}
	else if (y < m_Size.y - ButtonsHeight)
	{
		m_PressedButton = BUTTON_SLIDER;
		m_CurValue = GetValueFromPoint(MousePosition.y - ScreenPosition.y);

		m_pGuiSystem->LockElement(m_WeakThis.Lock());
		//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, true);
	}
	else if (y < m_Size.y - DownButtonHeight)
	{
		m_PressedButton = BUTTON_SECOND_UP;

		if (m_CurValue > 0)
			Scroll(-1);
	}
	else if (y < m_Size.y)
	{
		m_PressedButton = BUTTON_SECOND_DOWN;

		if (m_CurValue < m_MaxValue)
			Scroll(1);
	}

	//PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CGuiVerticalScrollBar::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return true;

	m_PressedButton = BUTTON_NONE;

	m_pGuiSystem->UnlockElement();
	//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, false);

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool CGuiVerticalScrollBar::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_PressedButton != 5)
		return true;

	ivec2 ScreenPosition = GetScreenPosition();

	m_CurValue = GetValueFromPoint(MousePosition.y - ScreenPosition.y);
	//PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiVerticalScrollBar::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiVerticalScrollBar::OnMouseLeave()
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, false);
}
