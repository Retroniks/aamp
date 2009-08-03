// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiscrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_SCROLLBAR
#define FRAMEWORK_GUI_SCROLLBAR

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		//
		// Scroll Bar
		//
		class CScrollBar : public CElement
		{
			F_RTC_DECLARE(CScrollBar, CElement);

			enum EScrollUnit
			{
				UNIT_VALUE,
				UNIT_PERCENT
			};

		public:
			CScrollBar();
			virtual ~CScrollBar() { }

			void			SetProperties(const CPropertyContainer &);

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

		//
		// Horizontal Scroll Bar
		//
		class CHorizontalScrollBar : public CScrollBar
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

			F_RTC_DECLARE(CHorizontalScrollBar, CScrollBar);

		public:
			CHorizontalScrollBar();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

		private:			
			bool			OnMouseClick(const NInputKit::CMouseController &, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

			int				GetValueFromPoint(int p);

		private:
			EButton			m_PressedButton;

			CSkin::CSkinPart 	m_LeftButtonUpImage;
			CSkin::CSkinPart 	m_LeftButtonDownImage;
			CSkin::CSkinPart 	m_RightButtonUpImage;
			CSkin::CSkinPart 	m_RightButtonDownImage;
			CSkin::CSkinPart 	m_SliderUpImage;
			CSkin::CSkinPart 	m_SliderDownImage;
			CSkin::CSkinPart 	m_FillImage;
		};

		//
		// Vertical Scroll Bar
		//
		class CVerticalScrollBar : public CScrollBar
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

			F_RTC_DECLARE(CVerticalScrollBar, CScrollBar);

		public:
			CVerticalScrollBar();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

		private:			
			bool			OnMouseClick(const NInputKit::CMouseController &, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

			int				GetValueFromPoint(int p);

		private:
			EButton			m_PressedButton;

			CSkin::CSkinPart 	m_UpButtonUpImage;
			CSkin::CSkinPart 	m_UpButtonDownImage;
			CSkin::CSkinPart 	m_DownButtonUpImage;
			CSkin::CSkinPart 	m_DownButtonDownImage;
			CSkin::CSkinPart 	m_SliderUpImage;
			CSkin::CSkinPart 	m_SliderDownImage;
			CSkin::CSkinPart 	m_FillImage;
		};
	}
}

#endif
