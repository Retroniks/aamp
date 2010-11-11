// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SCROLLBAR
#define FRAMEWORK_GTK_SCROLLBAR

#include <framework/base/registry.h>
#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKScrollBar : public FGTKElement
{
	F_CLASS_DECLARE(FGTKScrollBar, FGTKElement);

	enum EScrollUnit
	{
		UNIT_VALUE,
		UNIT_PERCENT
	};

public:
	FGTKScrollBar();
	virtual ~FGTKScrollBar() { }

	void			OnProperties(const FRegistry<>& );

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
// Class:		FGTKScrollBarHorizontal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKScrollBarHorizontal : public FGTKScrollBar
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

	F_CLASS_DECLARE(FGTKScrollBarHorizontal, FGTKScrollBar);

public:
	FGTKScrollBarHorizontal();

	void			OnCreate(FGTKSystem* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

private:
	bool			OnMouseClick(const CMouse&, int);
	bool			OnMouseRelease(const CMouse&, int);
	bool			OnMouseMove(const CMouse&);
	void			OnMouseEnter(const CMouse&);
	void			OnMouseLeave(const CMouse&);

	int				GetValueFromPoint(int p);

private:
	EButton			m_PressedButton;

	FGTKSkinPart 	m_SkinPart_LeftButtonUp;
	FGTKSkinPart 	m_SkinPart_LeftButtonDown;
	FGTKSkinPart 	m_SkinPart_RightButtonUp;
	FGTKSkinPart 	m_SkinPart_RightButtonDown;
	FGTKSkinPart 	m_SkinPart_SliderUp;
	FGTKSkinPart 	m_SkinPart_SliderDown;
	FGTKSkinPart 	m_SkinPart_Fill;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKScrollBarVertical
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKScrollBarVertical : public FGTKScrollBar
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

	F_CLASS_DECLARE(FGTKScrollBarVertical, FGTKScrollBar);

public:
	FGTKScrollBarVertical();

	void			OnCreate(FGTKSystem* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

private:
	bool			OnMouseClick(const CMouse&, int);
	bool			OnMouseRelease(const CMouse&, int);
	bool			OnMouseMove(const CMouse&);
	void			OnMouseEnter(const CMouse&);
	void			OnMouseLeave(const CMouse&);

	int				GetValueFromPoint(int p);

private:
	EButton			m_PressedButton;

	FGTKSkinPart 	m_SkinPart_UpButtonUp;
	FGTKSkinPart 	m_SkinPart_UpButtonDown;
	FGTKSkinPart 	m_SkinPart_DownButtonUp;
	FGTKSkinPart 	m_SkinPart_DownButtonDown;
	FGTKSkinPart 	m_SkinPart_SliderUp;
	FGTKSkinPart 	m_SkinPart_SliderDown;
	FGTKSkinPart 	m_SkinPart_Fill;
};

#endif
