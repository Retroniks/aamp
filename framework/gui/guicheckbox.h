// ----------------------------------------------------------------
// File: guicheckbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_CHECKBOX
#define FRAMEWORK_GUI_CHECKBOX

#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CGuiCheckBox : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiCheckBox, CGuiElement);

	public:
		CGuiCheckBox();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

		bool			IsChecked() const { return m_Checked; }

		TSignal1<bool>	ChangeSignal;

	private:
		bool			OnMouseDown(const ivec2 &MousePosition, int Button);

	private:
		bool			m_Checked;
		CString			m_Text;

		CGuiSkin::CImage m_CheckedImage;
		CGuiSkin::CImage m_UncheckedImage;
	};
}

#endif
