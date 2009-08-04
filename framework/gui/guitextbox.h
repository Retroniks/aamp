// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_TEXTBOX
#define FRAMEWORK_GUI_TEXTBOX

#include <framework/base/signal.h>
#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTypeEvent
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTypeEvent : public CGuiEvent
		{
		public:
			CTypeEvent(CElementSP Source, int Key, char Char) : CGuiEvent(Source), m_Key(Key), m_Char(Char) { }

			int GetKey() const { return m_Key; }
			char GetChar() const { return m_Char; }

		private:
			int m_Key;
			char m_Char;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTextBox
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTextBox : public CElement
		{
			F_RTC_DECLARE(CTextBox, CElement);

			typedef TSignal1<CTypeEvent> CSignalType;

		public:
			CTextBox();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			OnKeyEvent(const NInputKit::CController::SEvent &);
			bool			OnMouseClick(const NInputKit::CMouseController &, int Button);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int Button);
			bool			OnMouseMove(const NInputKit::CMouseController &);

			void			SetText(const CString &Text);
			void			SetReadOnly(bool b)				{ m_bReadOnly = b; }
			void			SetMultiLine(bool b)			{ m_bMultiLine = b; }
			void			SetEmbeddedMode(bool b)			{ m_bEmbeddedMode = b; }
			const CString&	GetText()				const	{ return m_Text; }

			CSignalType		Signal_OnType;

		private:
			bool			m_bReadOnly;
			bool			m_bMultiLine;
			bool			m_bEmbeddedMode;

			int				m_CursorPosition;
			float			m_BlinkTimer;

			CString			m_Text;
			CSkinPart		m_SkinPart;
		};
	}
}

#endif
