// ----------------------------------------------------------------
// File: guiscrollbar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_SCROLLBAR
#define FRAMEWORK_GUI_SCROLLBAR

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	//
	// Scroll Bar
	//
	class CGuiScrollBar : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiScrollBar, CGuiElement);

		enum EScrollUnit
		{
			UNIT_VALUE,
			UNIT_PERCENT
		};

	public:
		CGuiScrollBar();
		virtual ~CGuiScrollBar() { }

		void			SetProperties(const CPropertyContainer &);

		void			Scroll(int Steps);

		void			SetValue(int Value)									{ m_Value = Clamp(Value, 0, m_MaxValue); }
		void			SetMaxValue(int MaxValue)							{ m_MaxValue = Max(MaxValue, 0); }
		void			SetScrollChange(int Change)							{ m_ScrollChange = Change; }
		int				GetValue()									const	{ return m_Value; }
		int				GetMaxValue()								const	{ return m_MaxValue; }

	protected:
		int				m_Value;
		int				m_MaxValue;
		int				m_ScrollChange;
		EScrollUnit		m_ScrollUnit;
	};

	//
	// Horizontal Scroll Bar
	//
	class CGuiHorizontalScrollBar : public CGuiScrollBar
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

		RTTI_SINGLE_INHERITANCE(CGuiHorizontalScrollBar, CGuiScrollBar);

	public:
		CGuiHorizontalScrollBar();

		void			Initialize();
		void			SetProperties(const CPropertyContainer &);
		void			Draw();

	private:			
		bool			OnMouseDown(const ivec2 &, int);
		bool			OnMouseUp(const ivec2 &, int);
		bool			OnMouseMove(const NInputKit::CMouseController &);
		void			OnMouseEnter(const NInputKit::CMouseController &);
		void			OnMouseLeave(const NInputKit::CMouseController &);

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGuiSkin::CImage 	m_LeftButtonUpImage;
		CGuiSkin::CImage 	m_LeftButtonDownImage;
		CGuiSkin::CImage 	m_RightButtonUpImage;
		CGuiSkin::CImage 	m_RightButtonDownImage;
		CGuiSkin::CImage 	m_SliderUpImage;
		CGuiSkin::CImage 	m_SliderDownImage;
		CGuiSkin::CImage 	m_FillImage;
	};

	//
	// Vertical Scroll Bar
	//
	class CGuiVerticalScrollBar : public CGuiScrollBar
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

		RTTI_SINGLE_INHERITANCE(CGuiVerticalScrollBar, CGuiScrollBar);

	public:
		CGuiVerticalScrollBar();

		void			Initialize();
		void			SetProperties(const CPropertyContainer &);
		void			Draw();

	private:			
		bool			OnMouseDown(const ivec2 &, int);
		bool			OnMouseUp(const ivec2 &, int);
		bool			OnMouseMove(const NInputKit::CMouseController &);
		void			OnMouseEnter(const NInputKit::CMouseController &);
		void			OnMouseLeave(const NInputKit::CMouseController &);

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGuiSkin::CImage 	m_UpButtonUpImage;
		CGuiSkin::CImage 	m_UpButtonDownImage;
		CGuiSkin::CImage 	m_DownButtonUpImage;
		CGuiSkin::CImage 	m_DownButtonDownImage;
		CGuiSkin::CImage 	m_SliderUpImage;
		CGuiSkin::CImage 	m_SliderDownImage;
		CGuiSkin::CImage 	m_FillImage;
	};
}

#endif
