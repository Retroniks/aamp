// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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
			F_RTC_DECLARE(CCheckBox, CElement);

		public:
			CCheckBox();

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetChecked(bool b)			{ m_bChecked = b;}
			bool			IsChecked()			const	{ return m_bChecked; }

			TSignal1<bool>	Signal_OnChange;

		private:
			bool			OnMouseClick(const NInputKit::CMouseController &, int Button);

		private:
			bool			m_bChecked;
			CString			m_Text;

			CSkin::CSkinPart m_CheckedImage;
			CSkin::CSkinPart m_UncheckedImage;
		};
	}
}

#endif
