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
		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);

		void			Draw(const CGuiSkin *);
		void			SetText(const CString &Text) { m_Text = Text; }

	private:
		CString			m_Text;
	};
}

#endif
