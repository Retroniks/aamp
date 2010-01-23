// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_CHECKBOX
#define FRAMEWORK_GTK_CHECKBOX

#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_CheckBox
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_CheckBox : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_CheckBox, CGTK_Element);

	public:
		CGTK_CheckBox();

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

		void			SetChecked(bool b)			{ m_bChecked = b;}
		bool			IsChecked()			const	{ return m_bChecked; }

		TSignal1<bool>	Signal_OnChange;

	private:
		bool			OnMouseClick(const CMouse &, int Button);

	private:
		bool			m_bChecked;
		CString			m_Text;

		CGTK_SkinPart	m_SkinPart_Checked;
		CGTK_SkinPart	m_SkinPart_Unchecked;
	};
}

#endif
