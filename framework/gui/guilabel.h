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
	void OnProperties(const FRegistry<>& );
	void OnPaint(FCanvas* pCanvas);

	void SetText(const FString& Text) { m_Text = Text; }

private:
	FString m_Text;
};

#endif
