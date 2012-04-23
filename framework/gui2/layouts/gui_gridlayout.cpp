// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_gridlayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/gui2/gui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetGridLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetGridLayout : public FWidgetLayout
{
	F_CLASS_DECLARE(FWidgetGridLayout, FWidgetLayout);

public:
	virtual void ArrangeChildren();

private:
	int m_GridCountH;
	int m_GridCountV;
};

void FWidgetGridLayout::ArrangeChildren()
{

}

F_CLASS_REGISTER(FWidgetGridLayout);
