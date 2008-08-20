// ----------------------------------------------------------------
// File: guimacros.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_MACROS
#define FRAMEWORK_GUI_MACROS

namespace NFramework
{
	#define GUI_CONNECT_SIGNAL(SourceClass, SourceId, Signal, Function) \
		{ \
			CGuiElementSPtr Element = m_Frame->FindElement(SourceId); \
			if (IsType<##SourceClass>(Element.Get())) \
			{ \
				##SourceClass *pElement = (##SourceClass*)Element.Get(); \
				pElement->##Signal.Connect(##Function); \
			} \
		}

	#define GUI_MEMBER_FUNCTION0(MemberFn) new TMemberFunction0<ThisClass>(this, &ThisClass::##MemberFn)
	#define GUI_MEMBER_FUNCTION1(MemberFn, Arg0) new TMemberFunction0<ThisClass, ##Arg0>(this, &ThisClass::##MemberFn)
	#define GUI_MEMBER_FUNCTION2(MemberFn, Arg0, Arg1) new TMemberFunction0<ThisClass, ##Arg0, ##Arg1>(this, &ThisClass::##MemberFn)
}

#endif
