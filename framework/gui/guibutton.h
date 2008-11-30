// ----------------------------------------------------------------
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_BUTTON
#define FRAMEWORK_GUI_BUTTON

#include <framework/base/propertycontainer.h>
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	namespace NGui
	{
		//
		// Button
		//
		class CButton : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CButton, CElement);

		public:
			CButton();
			virtual ~CButton() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetText(const CString &Text) { m_Text = Text; }

			TSignal1<CGuiEvent&> ClickSignal;

		protected:
			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

		protected:
			int				m_ButtonStatus;
			ivec2			m_ClickTextOffset;
			CString			m_Text;

			CSkin::CImage	m_ButtonUpImage;
			CSkin::CImage	m_ButtonDownImage;
		};

		//
		// Tab Button
		//
		class CTabButton : public CButton
		{
			RTTI_SINGLE_INHERITANCE(CTabButton, CElement);

		public:
			CTabButton();

			void			Initialize();
			void			SetButtonState(int State) { m_ButtonStatus = State; }

		private:
			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);
		};

		//
		// Arrow Button
		//
		class CArrowButton : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CArrowButton, CElement);

		public:
			CArrowButton();

			void			Initialize();
			void			Draw();

		private:
			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

		private:
			uint8			m_ButtonStatus;
		};
	}
}

#endif
