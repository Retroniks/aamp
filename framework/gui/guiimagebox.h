// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_IMAGEBOX
#define FRAMEWORK_GTK_IMAGEBOX

#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ImageBox
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ImageBox : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_ImageBox, CGTK_Element);

	public:
		void			Initialize();
		void			SetImage(const CTextureSP &Image) { m_Texture = Image; }
		void			SetProperties(const CRegistry &);
		void			Draw();

	private:
		CTextureSP		m_Texture;
	};
}

#endif
