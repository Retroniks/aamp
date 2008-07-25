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
	// Frame
	class CGuiFrame : public CGuiElement
	{
	public:
		bool AddElementsFromPF(const char *pFilename);

	private:
		void CreateElements(const CPropertyContainer &Container, CGuiElement *pRootElement);
	};
}

#endif
