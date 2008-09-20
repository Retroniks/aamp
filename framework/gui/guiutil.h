// ----------------------------------------------------------------
// File: guiutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_UTIL
#define FRAMEWORK_GUI_UTIL

#include "guielement.h"

namespace NFramework
{
	class CString;

	namespace NGuiUtil
	{
		// Functions
		bool CreateElementsFromFile(CGuiElement* pRoot, const CString &Filename);

		// Macros
		#define GUI_CONNECT_SIGNAL(SourceClass, SourceId, Signal, Function) \
		{ \
			CGuiElementSPtr Element = m_Container->FindElement(SourceId); \
			if (RttiIsType<##SourceClass>(Element.Get())) \
			{ \
				##SourceClass *pElement = (##SourceClass*)Element.Get(); \
				pElement->##Signal.Connect(##Function); \
			} \
		}

		#define GUI_MEMBER_FUNCTION0(MemberFn) new TMemberFunction0<ThisClass>(this, &ThisClass::##MemberFn)
		#define GUI_MEMBER_FUNCTION1(MemberFn, Arg0) new TMemberFunction1<ThisClass, ##Arg0>(this, &ThisClass::##MemberFn)
		#define GUI_MEMBER_FUNCTION2(MemberFn, Arg0, Arg1) new TMemberFunction2<ThisClass, ##Arg0, ##Arg1>(this, &ThisClass::##MemberFn)
	}
}

#endif
