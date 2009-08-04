// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilabel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_LABEL
#define FRAMEWORK_GUI_LABEL

#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CLabel
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CLabel : public CElement
		{
			F_RTC_DECLARE(CLabel, CElement);

		public:
			void SetText(const CString &Text) { m_Text = Text; }
			void SetProperties(const CPropertyContainer &);
			void Draw();

		private:
			CString m_Text;
		};
	}
}

#endif
