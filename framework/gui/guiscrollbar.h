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
	namespace NGui
	{
		//
		// Scroll Bar
		//
		class CScrollBar : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CScrollBar, CElement);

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

			FW_RTTI_SINGLE_INHERITANCE(CHorizontalScrollBar, CScrollBar);

		public:
			CHorizontalScrollBar();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

		private:			
			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

			int				GetValueFromPoint(int p);

		private:
			EButton			m_PressedButton;

			CSkin::CImage 	m_LeftButtonUpImage;
			CSkin::CImage 	m_LeftButtonDownImage;
			CSkin::CImage 	m_RightButtonUpImage;
			CSkin::CImage 	m_RightButtonDownImage;
			CSkin::CImage 	m_SliderUpImage;
			CSkin::CImage 	m_SliderDownImage;
			CSkin::CImage 	m_FillImage;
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

			FW_RTTI_SINGLE_INHERITANCE(CVerticalScrollBar, CScrollBar);

		public:
			CVerticalScrollBar();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

		private:			
			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

			int				GetValueFromPoint(int p);

		private:
			EButton			m_PressedButton;

			CSkin::CImage 	m_UpButtonUpImage;
			CSkin::CImage 	m_UpButtonDownImage;
			CSkin::CImage 	m_DownButtonUpImage;
			CSkin::CImage 	m_DownButtonDownImage;
			CSkin::CImage 	m_SliderUpImage;
			CSkin::CImage 	m_SliderDownImage;
			CSkin::CImage 	m_FillImage;
		};
	}
}

#endif
