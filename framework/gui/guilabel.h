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
		//
		// Label
		//
		class CLabel : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CLabel, CElement);

		public:
			void			Draw();
			void			SetText(const CString &Text) { m_Text = Text; }

		private:
			CString			m_Text;
		};
	}
}

#endif
