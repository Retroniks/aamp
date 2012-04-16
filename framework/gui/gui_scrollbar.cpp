// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_scrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include "gui_scrollbar.h"

F_CLASS_REGISTER(FGUIScrollBarVertical);
F_CLASS_REGISTER(FGUIScrollBarHorizontal);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIScrollBar::FGUIScrollBar()
{
	m_Value = 0;
	m_MaxValue = 0;
	m_ScrollUnit = UNIT_VALUE;
	m_ScrollChange = 16;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBar::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	bool bUsePercent = false;

	Properties.GetValue("CurValue", m_Value);
	Properties.GetValue("MaxValue", m_MaxValue);
	Properties.GetValue("ScrollChange", m_ScrollChange);
	Properties.GetValue("UsePercentScrollUnit", bUsePercent);

	if (bUsePercent)
		m_ScrollUnit = UNIT_PERCENT;
	else
		m_ScrollUnit = UNIT_VALUE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Scroll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBar::Scroll(int nSteps)
{
	if (m_ScrollUnit == UNIT_VALUE)
		SetValue(m_Value + nSteps * m_ScrollChange);
	else if (m_ScrollUnit == UNIT_PERCENT)
		SetValue(m_Value + nSteps * m_MaxValue * m_ScrollChange / 100);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIScrollBarHorizontal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIScrollBarHorizontal::FGUIScrollBarHorizontal()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarHorizontal::OnCreate(FGUIRoot* pRoot)
{
	FGUIScrollBar::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("HorizontalScrollBar");

	ivec4 LeftButtonUp;
	ivec4 LeftButtonDown;
	ivec4 RightButtonUp;
	ivec4 RightButtonDown;
	ivec4 SliderUp;
	ivec4 SliderDown;
	ivec4 Fill;

	Properties.GetValue("LeftButtonUp", LeftButtonUp);
	Properties.GetValue("LeftButtonDown", LeftButtonDown);
	Properties.GetValue("RightButtonUp", RightButtonUp);
	Properties.GetValue("RightButtonDown", RightButtonDown);
	Properties.GetValue("SliderUp", SliderUp);
	Properties.GetValue("SliderDown", SliderDown);
	Properties.GetValue("Fill", Fill);

	m_SkinPart_LeftButtonUp = FGUISkinPart(LeftButtonUp);
	m_SkinPart_LeftButtonDown = FGUISkinPart(LeftButtonDown);
	m_SkinPart_RightButtonUp = FGUISkinPart(RightButtonUp);
	m_SkinPart_RightButtonDown = FGUISkinPart(RightButtonDown);
	m_SkinPart_SliderUp = FGUISkinPart(SliderUp);
	m_SkinPart_SliderDown = FGUISkinPart(SliderDown);
	m_SkinPart_Fill = FGUISkinPart(Fill);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarHorizontal::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIScrollBar::OnProperties(Properties);

	m_Size.y = m_SkinPart_Fill.GetHeight();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGUIScrollBarHorizontal::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;
	const int SliderWidth = m_SkinPart_SliderUp.GetWidth();

	const int w = m_Size.x - 2*ButtonsWidth - SliderWidth;
	const int half = w / (m_MaxValue * 2);

	return FClamp(m_MaxValue * (p - ButtonsWidth - SliderWidth/2 + half) / w, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarHorizontal::OnPaint(FCanvas* pCanvas)
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	m_pSkin->Paint(pCanvas, m_SkinPart_LeftButtonUp, ivec2(0, 0));
	m_pSkin->Paint(pCanvas, m_SkinPart_RightButtonUp, ivec2(LeftButtonWidth, 0));
	m_pSkin->Paint(pCanvas, m_SkinPart_LeftButtonUp, ivec2(m_Size.x - ButtonsWidth, 0));
	m_pSkin->Paint(pCanvas, m_SkinPart_RightButtonUp, ivec2(m_Size.x - RightButtonWidth, 0));

	m_pSkin->PaintTileH(pCanvas, m_SkinPart_Fill, FGUIRect(ButtonsWidth, 0, m_Size.x - ButtonsWidth, 0));

	int x = ButtonsWidth;

	if (m_MaxValue > 0)
	{
		int w = m_Size.x - 2 * ButtonsWidth - m_SkinPart_SliderUp.GetWidth();
		x += w * m_Value / m_MaxValue;
	}

	m_pSkin->Paint(pCanvas, m_SkinPart_SliderUp, ivec2(x, 0));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_LEFT:
			m_pSkin->Paint(pCanvas, m_SkinPart_LeftButtonDown, ivec2(0, 0));
			break;
		case BUTTON_FIRST_RIGHT:
			m_pSkin->Paint(pCanvas, m_SkinPart_RightButtonDown, ivec2(LeftButtonWidth, 0));
			break;
		case BUTTON_SECOND_LEFT:
			m_pSkin->Paint(pCanvas, m_SkinPart_LeftButtonDown, ivec2(m_Size.x - ButtonsWidth, 0));
			break;
		case BUTTON_SECOND_RIGHT:
			m_pSkin->Paint(pCanvas, m_SkinPart_RightButtonDown, ivec2(m_Size.x - RightButtonWidth, 0));
			break;
		case BUTTON_SLIDER:
			m_pSkin->Paint(pCanvas, m_SkinPart_SliderDown, ivec2(x, 0));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIScrollBarHorizontal::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button != F_INPUT_MOUSE_0)
		return true;

	const int LeftButtonWidth = m_SkinPart_LeftButtonUp.GetWidth();
	const int RightButtonWidth = m_SkinPart_RightButtonUp.GetWidth();
	const int ButtonsWidth = LeftButtonWidth + RightButtonWidth;

	ivec2 AbsolutePosition = GetAbsolutePosition();
	ivec2 MousePosition = InputState.GetMousePosition();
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

		m_pRoot->LockChild(m_This.Lock());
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
bool FGUIScrollBarHorizontal::OnMouseMove(const FInputState& InputState)
{
	if (m_PressedButton != BUTTON_SLIDER)
		return true;

	ivec2 AbsolutePosition = GetAbsolutePosition();

	m_Value = GetValueFromPoint(InputState.GetMousePosition().x - AbsolutePosition.x);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIScrollBarHorizontal::OnMouseRelease(const FInputState&, int Button)
{
	if (Button != F_INPUT_MOUSE_0)
		return true;

	m_PressedButton = BUTTON_NONE;

	m_pRoot->UnlockChild();
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarHorizontal::OnMouseEnter(const FInputState&)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarHorizontal::OnMouseLeave(const FInputState&)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_Y, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIScrollBarVertical
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIScrollBarVertical::FGUIScrollBarVertical()
{
	m_PressedButton = BUTTON_NONE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarVertical::OnCreate(FGUIRoot* pRoot)
{
	FGUIScrollBar::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("VerticalScrollBar");

	ivec4 UpButtonUp;
	ivec4 UpButtonDown;
	ivec4 DownButtonUp;
	ivec4 DownButtonDown;
	ivec4 SliderUp;
	ivec4 SliderDown;
	ivec4 Fill;

	Properties.GetValue("UpButtonUp", UpButtonUp);
	Properties.GetValue("UpButtonDown", UpButtonDown);
	Properties.GetValue("DownButtonUp", DownButtonUp);
	Properties.GetValue("DownButtonDown", DownButtonDown);
	Properties.GetValue("SliderUp", SliderUp);
	Properties.GetValue("SliderDown", SliderDown);
	Properties.GetValue("Fill", Fill);

	m_SkinPart_UpButtonUp = FGUISkinPart(UpButtonUp);
	m_SkinPart_UpButtonDown = FGUISkinPart(UpButtonDown);
	m_SkinPart_DownButtonUp = FGUISkinPart(DownButtonUp);
	m_SkinPart_DownButtonDown = FGUISkinPart(DownButtonDown);
	m_SkinPart_SliderUp = FGUISkinPart(SliderUp);
	m_SkinPart_SliderDown = FGUISkinPart(SliderDown);
	m_SkinPart_Fill = FGUISkinPart(Fill);

	m_Size.x = m_SkinPart_Fill.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarVertical::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIScrollBar::OnProperties(Properties);

	m_Size.x = m_SkinPart_Fill.GetWidth();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueFromPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGUIScrollBarVertical::GetValueFromPoint(int p)
{
	if (m_MaxValue == 0)
		return 0;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;
	const int SliderHeight = m_SkinPart_SliderUp.GetHeight();

	const int h = m_Size.y - 2*ButtonsHeight - SliderHeight;
	const int half = h / (m_MaxValue * 2);

	return FClamp(m_MaxValue * (p - ButtonsHeight - SliderHeight/2 + half) / h, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarVertical::OnPaint(FCanvas* pCanvas)
{
	if (m_Value > m_MaxValue)
		m_Value = m_MaxValue;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	m_pSkin->Paint(pCanvas, m_SkinPart_UpButtonUp, ivec2(0, 0));
	m_pSkin->Paint(pCanvas, m_SkinPart_DownButtonUp, ivec2(0, UpButtonHeight));
	m_pSkin->Paint(pCanvas, m_SkinPart_UpButtonUp, ivec2(0, m_Size.y - ButtonsHeight));
	m_pSkin->Paint(pCanvas, m_SkinPart_DownButtonUp, ivec2(0, m_Size.y - DownButtonHeight));

	m_pSkin->PaintTileV(pCanvas, m_SkinPart_Fill, ivec2(0, ButtonsHeight), m_Size.y - 2*ButtonsHeight);

	int y = ButtonsHeight;

	if (m_MaxValue > 0)
	{
		int h = m_Size.y - 2 * ButtonsHeight - m_SkinPart_SliderUp.GetHeight();
		y += h * m_Value / m_MaxValue;
	}

	m_pSkin->Paint(pCanvas, m_SkinPart_SliderUp, ivec2(0, y));

	switch (m_PressedButton)
	{
		case BUTTON_NONE:
			break;
		case BUTTON_FIRST_UP:
			m_pSkin->Paint(pCanvas, m_SkinPart_UpButtonDown, ivec2(0, 0));
			break;
		case BUTTON_FIRST_DOWN:
			m_pSkin->Paint(pCanvas, m_SkinPart_DownButtonDown,  ivec2(0, UpButtonHeight));
			break;
		case BUTTON_SECOND_UP:
			m_pSkin->Paint(pCanvas, m_SkinPart_UpButtonDown, ivec2(0, m_Size.y - ButtonsHeight));
			break;
		case BUTTON_SECOND_DOWN:
			m_pSkin->Paint(pCanvas, m_SkinPart_DownButtonDown, ivec2(0, m_Size.y - DownButtonHeight));
			break;
		case BUTTON_SLIDER:
			m_pSkin->Paint(pCanvas, m_SkinPart_SliderDown, ivec2(0, y));
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIScrollBarVertical::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button != 0)
		return true;

	const int UpButtonHeight = m_SkinPart_UpButtonUp.GetHeight();
	const int DownButtonHeight = m_SkinPart_DownButtonUp.GetHeight();
	const int ButtonsHeight = UpButtonHeight + DownButtonHeight;

	ivec2 AbsolutePosition = GetAbsolutePosition();
	ivec2 MousePosition = InputState.GetMousePosition();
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

		m_pRoot->LockChild(m_This.Lock());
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
bool FGUIScrollBarVertical::OnMouseRelease(const FInputState&, int Button)
{
	if (Button != 0)
		return true;

	m_PressedButton = BUTTON_NONE;

	m_pRoot->UnlockChild();
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, false);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIScrollBarVertical::OnMouseMove(const FInputState& InputState)
{
	if (m_PressedButton != 5)
		return true;

	ivec2 AbsolutePosition = GetAbsolutePosition();

	m_Value = GetValueFromPoint(InputState.GetMousePosition().y - AbsolutePosition.y);
	//PostEvent(CSystem::EVENT_CHANGE, m_CurValue);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarVertical::OnMouseEnter(const FInputState&)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBarVertical::OnMouseLeave(const FInputState&)
{
	m_PressedButton = BUTTON_NONE;
	//m_pGuiSystem->SetFlag(CSystem::FLAG_LOCK_MOUSE_X, false);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBar::SetValue(int Value)
{
	m_Value = FClamp(Value, 0, m_MaxValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMaxValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIScrollBar::SetMaxValue(int MaxValue)
{
	m_MaxValue = FMax(MaxValue, 0);
	m_Value = FClamp(m_Value, 0, m_MaxValue);
}
