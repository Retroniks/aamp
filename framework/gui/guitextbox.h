// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_TEXTBOX
#define FRAMEWORK_GTK_TEXTBOX

#include <framework/base/signal.h>
#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_TypeEvent
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_TypeEvent : public CGTK_Event
	{
	public:
		CGTK_TypeEvent(CGTK_ElementSP Source, int Key, char Char) : CGTK_Event(Source), m_Key(Key), m_Char(Char) { }

		int GetKey() const { return m_Key; }
		char GetChar() const { return m_Char; }

	private:
		int m_Key;
		char m_Char;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_TextBox
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_TextBox : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_TextBox, CGTK_Element);

		typedef TSignal1<CGTK_TypeEvent> CSignalType;

	public:
		CGTK_TextBox();

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

		void			OnKeyEvent(const CInputDevice::SEvent &);
		bool			OnMouseClick(const CMouse &, int Button);
		bool			OnMouseRelease(const CMouse &, int Button);
		bool			OnMouseMove(const CMouse &);

		void			SetText(const CString &Text);
		void			SetTextSize(int TextSize)		{ m_TextSize = TextSize; }
		void			SetReadOnly(bool b)				{ m_bReadOnly = b; }
		void			SetMultiLine(bool b)			{ m_bMultiLine = b; }
		void			SetEmbeddedMode(bool b)			{ m_bEmbeddedMode = b; }
		const CString&	GetText()				const	{ return m_Text; }

		CSignalType		Signal_OnType;

	private:
		void			SetCursorPos(int);

	private:
		bool			m_bReadOnly;
		bool			m_bMultiLine;
		bool			m_bEmbeddedMode;
		bool			m_bDoSelect;

		int				m_TextSize;
		int				m_CursorPos;
		int				m_SelectionPos;

		CString			m_Text;
		CGTK_SkinPart	m_SkinPart;
	};
}

#endif
