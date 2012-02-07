// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIScrollBar : public FGUIElement
{
	F_CLASS_DECLARE(FGUIScrollBar, FGUIElement);

	enum EScrollUnit
	{
		UNIT_VALUE,
		UNIT_PERCENT
	};

public:
	FGUIScrollBar();
	virtual ~FGUIScrollBar() { }

	void			OnProperties(const FPropertyTree<>& );

	void			Scroll(int Steps);

	void			SetValue(int Value);
	void			SetMaxValue(int MaxValue);
	void			SetScrollChange(int Change)							{ m_ScrollChange = Change; }
	int				GetValue()									const	{ return m_Value; }
	int				GetMaxValue()								const	{ return m_MaxValue; }

protected:
	int				m_Value;
	int				m_MaxValue;
	int				m_ScrollChange;
	EScrollUnit		m_ScrollUnit;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIScrollBarHorizontal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIScrollBarHorizontal : public FGUIScrollBar
{
	enum EButton
	{
		BUTTON_NONE,
		BUTTON_FIRST_LEFT,
		BUTTON_FIRST_RIGHT,
		BUTTON_SECOND_LEFT,
		BUTTON_SECOND_RIGHT,
		BUTTON_SLIDER
	};

	F_CLASS_DECLARE(FGUIScrollBarHorizontal, FGUIScrollBar);

public:
	FGUIScrollBarHorizontal();

	void			OnCreate(FGUIRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

private:
	bool			OnMouseClick(const FInputState&, int);
	bool			OnMouseRelease(const FInputState&, int);
	bool			OnMouseMove(const FInputState&);
	void			OnMouseEnter(const FInputState&);
	void			OnMouseLeave(const FInputState&);

	int				GetValueFromPoint(int p);

private:
	EButton			m_PressedButton;

	FGUISkinPart 	m_SkinPart_LeftButtonUp;
	FGUISkinPart 	m_SkinPart_LeftButtonDown;
	FGUISkinPart 	m_SkinPart_RightButtonUp;
	FGUISkinPart 	m_SkinPart_RightButtonDown;
	FGUISkinPart 	m_SkinPart_SliderUp;
	FGUISkinPart 	m_SkinPart_SliderDown;
	FGUISkinPart 	m_SkinPart_Fill;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIScrollBarVertical
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIScrollBarVertical : public FGUIScrollBar
{
	enum EButton
	{
		BUTTON_NONE,
		BUTTON_FIRST_UP,
		BUTTON_FIRST_DOWN,
		BUTTON_SECOND_UP,
		BUTTON_SECOND_DOWN,
		BUTTON_SLIDER
	};

	F_CLASS_DECLARE(FGUIScrollBarVertical, FGUIScrollBar);

public:
	FGUIScrollBarVertical();

	void			OnCreate(FGUIRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

private:
	bool			OnMouseClick(const FInputState&, int);
	bool			OnMouseRelease(const FInputState&, int);
	bool			OnMouseMove(const FInputState&);
	void			OnMouseEnter(const FInputState&);
	void			OnMouseLeave(const FInputState&);

	int				GetValueFromPoint(int p);

private:
	EButton			m_PressedButton;

	FGUISkinPart 	m_SkinPart_UpButtonUp;
	FGUISkinPart 	m_SkinPart_UpButtonDown;
	FGUISkinPart 	m_SkinPart_DownButtonUp;
	FGUISkinPart 	m_SkinPart_DownButtonDown;
	FGUISkinPart 	m_SkinPart_SliderUp;
	FGUISkinPart 	m_SkinPart_SliderDown;
	FGUISkinPart 	m_SkinPart_Fill;
};
