// ----------------------------------------------------------------
// File: guievent.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_EVENT
#define FRAMEWORK_GUI_EVENT

#include <framework/base/base.h>
#include "guielement.h"

namespace NFramework
{
	// Event
	class CGuiEvent
	{
	public:
		CGuiEvent(CGuiElementSPtr Source) : m_Source(Source) { }

		CGuiElementSPtr GetSource() { return m_Source; }

	private:
		CGuiElementSPtr m_Source;
	};
}

#endif
