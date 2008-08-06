// ----------------------------------------------------------------
// File: guilabel.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_LABEL
#define FRAMEWORK_GUI_LABEL

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	//
	// Label
	//
	class CGuiLabel : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiLabel, CGuiElement);

	public:
		void			DrawText(const CGuiSkin *);
		void			SetText(const CString &Text) { m_Text = Text; }

	protected:
		CString			m_Text;
	};
}

#endif
