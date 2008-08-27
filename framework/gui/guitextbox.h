// ----------------------------------------------------------------
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TEXTBOX
#define FRAMEWORK_GUI_TEXTBOX

#include <framework/base/signal.h>
#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CGuiTypeEvent : public CGuiEvent
	{
	public:
		CGuiTypeEvent(CGuiElementSPtr Source, int Key, char Char) : CGuiEvent(Source), m_Key(Key), m_Char(Char) { }

		int GetKey() const { return m_Key; }
		char GetChar() const { return m_Char; }

	private:
		int m_Key;
		char m_Char;
	};

	//
	// Text Box
	//
	class CGuiTextBox : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiTextBox, CGuiElement);

	public:
		CGuiTextBox();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

		void			OnKeyEvent(const NInputKit::CController::SEvent &);
		bool			OnMouseDown(const ivec2 &MousePosition, int Button);
		bool			OnMouseUp(const ivec2 &MousePosition, int Button);
		bool			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

		void			SetText(const CString &Text);
		void			SetMultiLine(bool b)			{ m_MultiLine = b; }
		void			SetEmbeddedMode(bool b)			{ m_EmbeddedMode = b; }
		const CString&	GetText()				const	{ return m_Text; }

		TSignal1<CGuiTypeEvent&> TypeSignal;

	private:
		bool			m_MultiLine;
		bool			m_EmbeddedMode;

		int				m_CursorPosition;
		float			m_BlinkTimer;

		CString			m_Text;
		CGuiSkin::CImage m_Image;
	};
}

#endif
