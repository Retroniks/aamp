// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_IMAGEBOX
#define FRAMEWORK_GTK_IMAGEBOX

#include <framework/base/registry.h>
#include <framework/render/texture.h>
#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ImageBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ImageBox : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_ImageBox, CGTK_Element);

public:
	void			Initialize();
	void			SetImage(const FTextureSP& Image) { m_Texture = Image; }
	void			SetProperties(const FRegistry<> &);
	void			OnPaint(FCanvas* pCanvas);

private:
	FTextureSP		m_Texture;
};

#endif
