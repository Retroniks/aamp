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
	namespace NGui
	{
		class CCheckBox : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CCheckBox, CElement);

		public:
			CCheckBox();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetChecked(bool b)			{ m_bChecked = b;}
			bool			IsChecked()			const	{ return m_bChecked; }

			TSignal1<bool>	ChangeSignal;

		private:
			bool			OnMouseDown(const NInputKit::CMouseController &, int Button);

		private:
			bool			m_bChecked;
			CString			m_Text;

			CSkin::CImage m_CheckedImage;
			CSkin::CImage m_UncheckedImage;
		};
	}
}

#endif
