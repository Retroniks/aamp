// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "guielement.h"

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKUtil
{
public:
	static bool CreateElementsFromFile(FGTKElement* pRoot, const FString& Filename);

private:
	static void CreateElements(FGTKElement* pRoot, const FRegistry<>& );
};

// Macros
#define F_GTK_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
{																							\
	FSharedPtr<SourceClass> Element = RefereceObject->FindChild<SourceClass>(SourceId);	\
	if (Element.IsValidPtr())																\
		Element->Signal.AddListener(Function);													\
}
