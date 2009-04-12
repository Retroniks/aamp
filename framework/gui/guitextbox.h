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
		class CTypeEvent : public CGuiEvent
		{
		public:
			CTypeEvent(CElementSPtr Source, int Key, char Char) : CGuiEvent(Source), m_Key(Key), m_Char(Char) { }

			int GetKey() const { return m_Key; }
			char GetChar() const { return m_Char; }

		private:
			int m_Key;
			char m_Char;
		};

		//
		// Text Box
		//
		class CTextBox : public CElement
		{
			FW_RTC_DECLARE(CTextBox, CElement);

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

			TSignal1<CTypeEvent> OnTypeSignal;

		private:
			bool			m_bReadOnly;
			bool			m_bMultiLine;
			bool			m_bEmbeddedMode;

			int				m_CursorPosition;
			float			m_BlinkTimer;

			CString			m_Text;
			CSkin::CImage m_Image;
		};
	}
}

#endif
