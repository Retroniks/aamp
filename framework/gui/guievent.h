// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guievent.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_EVENT
#define FRAMEWORK_GTK_EVENT

#include <framework/base/base.h>

namespace NFramework
{
	class CGTK_Element;

	typedef TSharedPtr<CGTK_Element> CGTK_ElementSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Event
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Event
	{
	public:
		CGTK_Event(CGTK_ElementSP Source) : m_Source(Source) { }
		virtual ~CGTK_Event() { }

		CGTK_ElementSP GetSource() { return m_Source; }

	private:
		CGTK_ElementSP m_Source;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_FocusEvent
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_FocusEvent : public CGTK_Event
	{
	public:
		CGTK_FocusEvent(CGTK_ElementSP Source, bool bFocus) : CGTK_Event(Source), m_bFocus(bFocus) { }

		bool InFocus() const { return m_bFocus; }

	private:
		bool m_bFocus;
	};
}

#endif
