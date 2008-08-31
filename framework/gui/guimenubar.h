// ----------------------------------------------------------------
// File: guimenubar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_MENUBAR
#define FRAMEWORK_GUI_MENUBAR

#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CString;

	// Frame
	class CGuiMenuBar : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiMenuBar, CGuiElement);

	public:
		void Initialize();
		void SetProperties(const CPropertyContainer &);
		void Draw();

	private:
		CGuiSkin::CImage m_Image;
	};
}

#endif
