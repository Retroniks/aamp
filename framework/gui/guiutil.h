// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_UTIL
#define FRAMEWORK_GTK_UTIL

#include "guielement.h"

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_Util
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_Util
{
public:
	static bool CreateElementsFromFile(CGTK_Element* pRoot, const FString &Filename);

private:
	static void CreateElements(CGTK_Element* pRoot, const FRegistry<> &);
};

// Macros
#define F_GTK_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
{																							\
	FSharedPtr<SourceClass> Element = RefereceObject->FindElement<SourceClass>(SourceId);	\
	if (Element.IsValidPtr())																\
		Element->Signal.AddListener(Function);													\
}

#endif
