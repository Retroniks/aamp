// ----------------------------------------------------------------
// File: guiimage.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_IMAGE
#define FRAMEWORK_GUI_IMAGE

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	//
	// Image
	//
	class CGuiImage : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiImage, CGuiElement);

	public:
		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);
		bool			OnMouseMove(const ivec2 &, const ivec2 &) { return false; }

		void			SetImage(const CTextureSPtr &Image) { m_Image = Image; }

	private:
		CTextureSPtr	m_Image;
	};
}

#endif
