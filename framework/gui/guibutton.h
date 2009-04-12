// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_BUTTON
#define FRAMEWORK_GUI_BUTTON

#include <framework/base/propertycontainer.h>
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	namespace NGui
	{
		// Standard button look
		class CStandardButtonLook : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);
			virtual ivec2 GetSize() const { return m_ButtonUpImage.GetSize(); }

			CSkin::CImage m_ButtonUpImage;
			CSkin::CImage m_ButtonDownImage;
		};

		// Toggle button look
		class CToggleButtonLook : public CStandardButtonLook
		{
		public:
			static CElementLook* Create(const CSkin *);
		};

		// Tab button look
		class CTabButtonLook : public CStandardButtonLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);
		};

		// Click event
		class CButtonEvent : public CGuiEvent
		{
		public:
			CButtonEvent(CElementSPtr Source, bool bDown) : CGuiEvent(Source), m_bDown(bDown) { }

			bool IsDown() const { return m_bDown; }

		private:
			bool m_bDown;
		};

		// Button class
		class CButton : public CElement
		{
			FW_RTC_DECLARE(CButton, CElement);

		public:
			enum EType
			{
				TYPE_STANDARD,
				TYPE_TOGGLE,
				TYPE_TAB,
				MAX_TYPES
			};

		public:
			CButton();
			virtual ~CButton() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetType(EType Type)				{ m_Type = Type; }
			void			SetText(const CString &Text)	{ m_Text = Text; }
			void			SetDown(bool bDown)				{ m_bDown = bDown; }

			TSignal1<CButtonEvent> OnClickSignal;

		protected:
			void			CreateLook();

			bool			OnMouseClick(const NInputKit::CMouseController &, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

		protected:
			bool			m_bDown;
			ivec2			m_ClickTextOffset;
			EType			m_Type;
			CString			m_Text;

			CSkin::CImage	m_ButtonUpImage;
			CSkin::CImage	m_ButtonDownImage;
		};
	}
}

#endif
