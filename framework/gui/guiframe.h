// ----------------------------------------------------------------
// File: guiframe.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_FRAME
#define FRAMEWORK_GUI_FRAME

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CString;
	class CGuiEventHandler;

	// Frame
	class CGuiFrame : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiFrame, CGuiElement);

	public:
		bool AddElementsFromPF(const CString &Filename);
		void SetEventHandler(CGuiEventHandler *);

		bool IsPointInside(const ivec2 &p) const;

	private:
		void CreateElements(const CPropertyContainer &Container, CGuiElement *pRootElement);
		void SetEventHandler(CGuiElement *, CGuiEventHandler *);
	};
}

#endif
