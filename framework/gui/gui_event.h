// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_event.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

class FGUIElement;

typedef FSharedPtr<FGUIElement> FGUIElementSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIEvent
{
public:
	FGUIEvent(FGUIElementSP Source) : m_Source(Source) { }
	virtual ~FGUIEvent() { }

	FGUIElementSP GetSource() { return m_Source; }

private:
	FGUIElementSP m_Source;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIFocusEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIFocusEvent : public FGUIEvent
{
public:
	FGUIFocusEvent(FGUIElementSP Source, bool bFocus) : FGUIEvent(Source), m_bFocus(bFocus) { }

	bool InFocus() const { return m_bFocus; }

private:
	bool m_bFocus;
};
