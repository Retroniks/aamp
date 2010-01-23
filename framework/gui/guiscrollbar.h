// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SCROLLBAR
#define FRAMEWORK_GTK_SCROLLBAR

#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ScrollBar
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ScrollBar : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_ScrollBar, CGTK_Element);

		enum EScrollUnit
		{
			UNIT_VALUE,
			UNIT_PERCENT
		};

	public:
		CGTK_ScrollBar();
		virtual ~CGTK_ScrollBar() { }

		void			SetProperties(const CRegistry &);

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
	// Class:		CGTK_HorizontalScrollBar
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_HorizontalScrollBar : public CGTK_ScrollBar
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

		F_CLASS_DECLARE(CGTK_HorizontalScrollBar, CGTK_ScrollBar);

	public:
		CGTK_HorizontalScrollBar();

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

	private:			
		bool			OnMouseClick(const CMouse &, int);
		bool			OnMouseRelease(const CMouse &, int);
		bool			OnMouseMove(const CMouse &);
		void			OnMouseEnter(const CMouse &);
		void			OnMouseLeave(const CMouse &);

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGTK_SkinPart 	m_SkinPart_LeftButtonUp;
		CGTK_SkinPart 	m_SkinPart_LeftButtonDown;
		CGTK_SkinPart 	m_SkinPart_RightButtonUp;
		CGTK_SkinPart 	m_SkinPart_RightButtonDown;
		CGTK_SkinPart 	m_SkinPart_SliderUp;
		CGTK_SkinPart 	m_SkinPart_SliderDown;
		CGTK_SkinPart 	m_SkinPart_Fill;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_VerticalScrollBar
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_VerticalScrollBar : public CGTK_ScrollBar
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

		F_CLASS_DECLARE(CGTK_VerticalScrollBar, CGTK_ScrollBar);

	public:
		CGTK_VerticalScrollBar();

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

	private:			
		bool			OnMouseClick(const CMouse &, int);
		bool			OnMouseRelease(const CMouse &, int);
		bool			OnMouseMove(const CMouse &);
		void			OnMouseEnter(const CMouse &);
		void			OnMouseLeave(const CMouse &);

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGTK_SkinPart 	m_SkinPart_UpButtonUp;
		CGTK_SkinPart 	m_SkinPart_UpButtonDown;
		CGTK_SkinPart 	m_SkinPart_DownButtonUp;
		CGTK_SkinPart 	m_SkinPart_DownButtonDown;
		CGTK_SkinPart 	m_SkinPart_SliderUp;
		CGTK_SkinPart 	m_SkinPart_SliderDown;
		CGTK_SkinPart 	m_SkinPart_Fill;
	};
}

#endif
