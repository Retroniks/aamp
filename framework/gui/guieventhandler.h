// ----------------------------------------------------------------
// File: guieventhandler.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_EVENTHANDLER
#define FRAMEWORK_GUI_EVENTHANDLER

#include <framework/base/base.h>

namespace NFramework
{
	class CGuiEventHandler
	{
	public:
		virtual void OnClose(const CString &Id) { }
		virtual void OnClick(const CString &Id) { }
		virtual void OnSelect(const CString &Id, int Index) { }
	};
}

#endif
