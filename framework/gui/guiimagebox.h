// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKImageBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKImageBox : public FGTKElement
{
	F_CLASS_DECLARE(FGTKImageBox, FGTKElement);

public:
	void			OnCreate(FGTKRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

private:
	FTexture		m_Texture;
};
