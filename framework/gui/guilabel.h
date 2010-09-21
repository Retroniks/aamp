// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilabel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_LABEL
#define FRAMEWORK_GTK_LABEL

#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKLabel : public FGTKElement
{
	F_CLASS_DECLARE(FGTKLabel, FGTKElement);

public:
	void SetText(const FString& Text) { m_Text = Text; }
	void SetProperties(const FRegistry<>& );
	void OnPaint(FCanvas* pCanvas);

private:
	FString m_Text;
};

#endif
