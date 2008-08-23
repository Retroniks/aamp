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

	// Frame
	class CGuiFrame : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiFrame, CGuiElement);

	public:
		bool AddElementsFromPF(const CString &Filename);

		bool IsPointInside(const ivec2 &p) const;

	private:
		void CreateElements(const CPropertyContainer &Container, CGuiElement *pRootElement);
	};
}

#endif
