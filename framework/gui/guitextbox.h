// ----------------------------------------------------------------
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TEXTBOX
#define FRAMEWORK_GUI_TEXTBOX

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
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

		void			SetText(const CString &Text) { m_Text = Text; }

	private:
		bool			m_MultiLine;
		bool			m_BorderLess;

		int				m_CursorPosition;

		CString			m_Text;
		CGuiSkin::CImage m_Image;
	};
}

#endif
