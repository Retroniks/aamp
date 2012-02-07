// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "guielement.h"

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
	static void CreateElements(FGUIElement* pRoot, const FPropertyTree<>& );
};

// Macros
#define F_GUI_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
{																							\
	FSharedPtr<SourceClass> Element = RefereceObject->FindChild<SourceClass>(SourceId);		\
	if (Element)																			\
		Element->Signal.AddListener(Function);												\
}
