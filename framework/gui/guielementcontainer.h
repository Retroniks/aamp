// ----------------------------------------------------------------
// File: guielementcontainer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_ELEMENTCONTAINER
#define FRAMEWORK_GUI_ELEMENTCONTAINER

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CString;

	// Frame
	class CGuiElementContainer : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiElementContainer, CGuiElement);

	public:
		bool IsPointInside(const ivec2 &p) const;
	};
}

#endif
