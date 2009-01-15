// ----------------------------------------------------------------
// File: guilabel.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_LABEL
#define FRAMEWORK_GUI_LABEL

#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		// Text label
		class CLabel : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CLabel, CElement);

		public:
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			SetText(const CString &Text) { m_Text = Text; }

		private:
			CString			m_Text;
		};
	}
}

#endif
