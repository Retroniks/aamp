// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_checkbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_util.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCheckBox : public FWidget
{
	F_CLASS_DECLARE(FCheckBox, FWidget);

public:
	enum LStatus
	{
		STATUS_CHECKED,
		STATUS_UNCHECKED,
	};

	FCheckBox() : m_Status(STATUS_UNCHECKED) { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint check box
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Returns the current status
	LStatus GetStatus() const { return m_Status; }

private:
	LStatus m_Status;
	FString m_Text;
	FStringHash m_Event;
	mutable FCachedDesiredSize m_CachedDesiredSize;
};
