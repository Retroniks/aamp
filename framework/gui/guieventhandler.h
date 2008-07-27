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
		virtual void OnClick(int32 Id) { }
	};
}

#endif
