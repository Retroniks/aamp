// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_eventcontext.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

class FUIEvent;
class FStringHash;
struct FArrangedWidget;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FEventContext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FEventContext
{
public:
	// Construct
	FEventContext(FArrangedWidget* pArrangedWidget) : m_pArrangedWidget(pArrangedWidget) { }
	// Invoke event
	void InvokeEvent(const FStringHash& NameHash, class FUIEvent* pEvent);

	//void StartTextInput();
	//void StopTextInput();

private:
	FArrangedWidget* m_pArrangedWidget;
};
