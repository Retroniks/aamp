// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilabel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_LABEL
#define FRAMEWORK_GTK_LABEL

#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Label
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Label : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_Label, CGTK_Element);

	public:
		void SetText(const CString &Text) { m_Text = Text; }
		void SetProperties(const CRegistry &);
		void Draw();

	private:
		CString m_Text;
	};
}

#endif
