// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_selectablewidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSelectableWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSelectableWidget : public FWidget
{
	F_CLASS_DECLARE(FSelectableWidget, FWidget);

public:
	FSelectableWidget() : m_bSelected(false) { }
	~FSelectableWidget() { }

	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Sets the selected status
	void SetSelected(bool bSelected) { m_bSelected = bSelected; }
	// Returns true if selected
	bool IsSelected() const { return m_bSelected; }

private:
	bool m_bSelected;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSelectableWidgetGroup
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TPARENT>
class FSelectableWidgetGroup : public TPARENT
{
};
