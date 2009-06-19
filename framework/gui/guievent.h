// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guievent.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_EVENT
#define FRAMEWORK_GUI_EVENT

#include <framework/base/base.h>

namespace NFramework
{
	namespace NGui
	{
		class CElement;

		typedef TSharedPtr<CElement> CElementSP;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CGuiEvent
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CGuiEvent
		{
		public:
			CGuiEvent(CElementSP Source) : m_Source(Source) { }
			virtual ~CGuiEvent() { }

			CElementSP GetSource() { return m_Source; }

		private:
			CElementSP m_Source;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFocusEvent
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFocusEvent : public CGuiEvent
		{
		public:
			CFocusEvent(CElementSP Source, bool bFocus) : CGuiEvent(Source), m_bFocus(bFocus) { }

			bool InFocus() const { return m_bFocus; }

		private:
			bool m_bFocus;
		};
	}
}

#endif
