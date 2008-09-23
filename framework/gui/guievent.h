// ----------------------------------------------------------------
// File: guievent.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_EVENT
#define FRAMEWORK_GUI_EVENT

#include <framework/base/base.h>

namespace NFramework
{
	namespace NGui
	{
		class CElement;
		typedef TSharedPtr<CElement> CElementSPtr;

		// Event
		class CGuiEvent
		{
		public:
			CGuiEvent(CElementSPtr Source) : m_Source(Source) { }

			CElementSPtr GetSource() { return m_Source; }

		private:
			CElementSPtr m_Source;
		};

		// Focus event
		class CFocusEvent : public CGuiEvent
		{
		public:
			CFocusEvent(CElementSPtr Source, bool Focus) : CGuiEvent(Source), m_Focus(Focus) { }

			bool InFocus() const { return m_Focus; }

		private:
			bool m_Focus;
		};
	}
}

#endif
