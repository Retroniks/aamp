// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_UTIL
#define FRAMEWORK_GUI_UTIL

#include "guielement.h"

namespace NFramework
{
	class CString;

	namespace NGui
	{
		// Functions
		bool CreateElementsFromFile(CElement* pRoot, const CString &Filename);

		// Macros
		#define FW_GUI_CONNECT_SIGNAL(RefereceObject, SourceClass, SourceId, Signal, Function)		\
		{																							\
			TSharedPtr<SourceClass> Element = RefereceObject->FindElement<SourceClass>(SourceId);	\
			if (Element.IsValidPtr())																\
				Element->Signal.Connect(Function);													\
		}
	}
}

#endif
