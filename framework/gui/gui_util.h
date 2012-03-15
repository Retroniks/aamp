// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_util.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "gui_element.h"

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIUtil
{
public:
	static bool CreateElementsFromFile(FGUIElement* pRoot, const FString& Filename);

private:
	static void CreateElements(FGUIElement* pRoot, const FPropertyTreeHashKey& );
};

// Macros
#define F_GUI_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
{																							\
	FSharedPtr<SourceClass> Element = RefereceObject->FindChild<SourceClass>(SourceId);		\
	if (Element)																			\
		Element->Signal.AddListener(Function);												\
}
