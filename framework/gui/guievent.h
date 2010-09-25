// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guievent.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_EVENT_H
#define FRAMEWORK_GTK_EVENT_H

#include <framework/base/base.h>

class FGTKElement;

typedef FSharedPtr<FGTKElement> FGTKElementSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKEvent
{
public:
	FGTKEvent(FGTKElementSP Source) : m_Source(Source) { }
	virtual ~FGTKEvent() { }

	FGTKElementSP GetSource() { return m_Source; }

private:
	FGTKElementSP m_Source;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKFocusEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKFocusEvent : public FGTKEvent
{
public:
	FGTKFocusEvent(FGTKElementSP Source, bool bFocus) : FGTKEvent(Source), m_bFocus(bFocus) { }

	bool InFocus() const { return m_bFocus; }

private:
	bool m_bFocus;
};

#endif
