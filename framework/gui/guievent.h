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
	class CGuiElement;
	typedef TSharedPtr<CGuiElement> CGuiElementSPtr;

	// Event
	class CGuiEvent
	{
	public:
		CGuiEvent(CGuiElementSPtr Source) : m_Source(Source) { }

		CGuiElementSPtr GetSource() { return m_Source; }

	private:
		CGuiElementSPtr m_Source;
	};

	// Focus event
	class CFocusEvent : public CGuiEvent
	{
	public:
		CFocusEvent(CGuiElementSPtr Source, bool Focus) : CGuiEvent(Source), m_Focus(Focus) { }

		bool InFocus() const { return m_Focus; }

	private:
		bool m_Focus;
	};
}

#endif
