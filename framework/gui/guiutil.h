// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_UTIL
#define FRAMEWORK_GTK_UTIL

#include "guielement.h"

namespace NFramework
{
	class CString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Util
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Util
	{
	public:
		static bool CreateElementsFromFile(CGTK_Element* pRoot, const CString &Filename);
	};

	// Macros
	#define F_GTK_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
	{																							\
		TSharedPtr<SourceClass> Element = RefereceObject->FindElement<SourceClass>(SourceId);	\
		if (Element.IsValidPtr())																\
			Element->Signal.AddListener(Function);													\
	}
}

#endif
