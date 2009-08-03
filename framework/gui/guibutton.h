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
		class CButton;

		typedef TWeakPtr<CButton> CButtonWP;
		typedef TSharedPtr<CButton> CButtonSP;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CButtonLook_Standard
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CButtonLook_Standard : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			void Draw(CCanvas *, CSkin *, CElement *, uint32 Data);
			ivec2 GetSize() const { return m_ButtonUpImage.GetSize(); }

			CSkin::CSkinPart m_ButtonUpImage;
			CSkin::CSkinPart m_ButtonDownImage;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CButtonLook_Toggle
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CButtonLook_Toggle : public CButtonLook_Standard
		{
		public:
			static CElementLook* Create(const CSkin *);
			void Draw(CCanvas *, CSkin *, CElement *, uint32 Data);
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CButtonLook_Tab
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CButtonLook_Tab : public CButtonLook_Standard
		{
		public:
			static CElementLook* Create(const CSkin *);
			void Draw(CCanvas *, CSkin *, const ivec2 &Position, const ivec2 &Size, uint32 Data);
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CButtonEvent_Click
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CButtonEvent_Click : public CGuiEvent
		{
		public:
			CButtonEvent_Click(CElementSP Source, bool bDown) : CGuiEvent(Source), m_bDown(bDown) { }

			bool IsDown() const { return m_bDown; }

		private:
			bool m_bDown;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CButton
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CButton : public CElement
		{
			F_RTC_DECLARE(CButton, CElement);

			typedef TSignal1<CButtonEvent_Click> CSignalClick;

		public:
			enum EType
			{
				TYPE_STANDARD,
				TYPE_TOGGLE,
				TYPE_TAB,
				MAX_TYPES
			};

		public:
			CButton(EType Type = TYPE_STANDARD);
			virtual ~CButton() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetText(const CString &Text)	{ m_Text = Text; }
			void			SetDown(bool bDown)				{ m_bDown = bDown; }

			EType			GetType()				const	{ return m_Type; }
			const CString&	GetText()				const	{ return m_Text; }

			CSignalClick	Signal_OnClick;

		protected:
			void			CreateLook();

			bool			OnMouseClick(const NInputKit::CMouseController &, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			void			OnMouseEnter(const NInputKit::CMouseController &);
			void			OnMouseLeave(const NInputKit::CMouseController &);

		protected:
			bool			m_bDown;
			EType			m_Type;
			CString			m_Text;

			CSkin::CSkinPart	m_ButtonUpImage;
			CSkin::CSkinPart	m_ButtonDownImage;
		};
	}
}

#endif
