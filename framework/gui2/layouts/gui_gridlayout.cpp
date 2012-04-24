// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_gridlayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/gui2/gui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetLayoutGrid
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetLayoutGrid : public FWidgetLayout
{
	F_CLASS_DECLARE(FWidgetLayoutGrid, FWidgetLayout);

public:
	virtual void ArrangeChildren();

private:
	int m_GridCountH;
	int m_GridCountV;
};

void FWidgetLayoutGrid::ArrangeChildren()
{

}

F_CLASS_REGISTER(FWidgetLayoutGrid);
