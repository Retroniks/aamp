// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_listview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FListView : public FWidget
{
	F_CLASS_DECLARE(FListView, FWidget);

public:
	FListView() { }

	// Construct list view
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint list view
	virtual void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);
	//
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	//
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	//
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);

protected:
	// Calculates the buttons desired size
	virtual ivec2 GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	FString m_Text;
	FStringHash m_ClickEvent;

	LType m_Type;
	LStatus m_Status;
};
