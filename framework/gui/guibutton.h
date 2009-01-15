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
			CButtonEvent(CElementSPtr Source, bool DownFlag) : CGuiEvent(Source), m_DownFlag(DownFlag) { }

			bool IsDown() const { return m_DownFlag; }

		private:
			bool m_DownFlag;
		};

		// Button class
		class CButton : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CButton, CElement);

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
			void			SetDownFlag(bool DownFlag)		{ m_DownFlag = DownFlag; }

			TSignal1<CButtonEvent> ClickSignal;

		protected:
			void			CreateLook();

			bool			OnMouseDown(const NInputKit::CMouseController &, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

		protected:
			int				m_DownFlag;
			ivec2			m_ClickTextOffset;
			EType			m_Type;
			CString			m_Text;

			CSkin::CImage	m_ButtonUpImage;
			CSkin::CImage	m_ButtonDownImage;
		};
	}
}

#endif
