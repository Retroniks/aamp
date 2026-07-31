// ----------------------------------------------------------------
// File: ui_divider.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FDivider
// Description:	Draggable divider strip used by resizable layouts
// ----------------------------------------------------------------
class FDivider : public FWidget
{
	F_CLASS_DECLARE(FDivider, FWidget);

public:
	enum LAxis
	{
		AXIS_VERTICAL,		// Moves vertically, horizontal strip, resize north-south
		AXIS_HORIZONTAL,	// Moves horizontally, vertical strip, resize east-west
	};

	FDivider(LAxis Axis = AXIS_VERTICAL);

	// Applies the axis styles, which the base class would otherwise overwrite
	virtual void Construct() override;
	// Paints the strip, preceded by an opaque backdrop when one is enabled
	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect& Rect, int PaintFlags) const override;
	// Returns the style matching the current drag state
	virtual const FStyle& GetStyle(const FStyleSheet*) const override;
	// Returns true if the position is within the strip and the divider is interactive
	virtual bool OnHitTest(const ivec2& Position) const override;
	// Begin dragging
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Finish dragging
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Drive the drag and request the resize cursor
	virtual bool OnMouseMove(const FInputState&) override;
	// Set the hovered state
	virtual void OnMouseEnter(const FInputState&) override;
	// Clear the hovered state
	virtual void OnMouseLeave(const FInputState&) override;

	// Set the drag axis and the matching state styles
	void SetAxis(LAxis Axis);
	// Cancel any drag and clear the hovered state
	void Reset();
	// Enable or disable hit testing without hiding the strip
	void SetInteractive(bool bInteractive) { m_bInteractive = bInteractive; }
	// Paint an opaque backdrop behind the strip, for dividers on a transparent surface
	void SetOpaque(bool bOpaque) { m_bOpaque = bOpaque; }
	// Returns the drag axis
	LAxis GetAxis() const { return m_Axis; }
	// Returns true while the divider is being dragged
	bool IsDragging() const { return m_bDragging; }
	// Returns the mouse coordinate along the drag axis, only valid while dragging
	int GetDragCoordinate() const { return m_DragCoordinate; }
	// Returns the strip thickness along the drag axis
	int GetThickness(const FStyleSheet*) const;

	// Returns the coordinate of a position along the drag axis
	int GetAxisCoordinate(const ivec2& Position) const { return m_Axis == AXIS_VERTICAL ? Position.y : Position.x; }
	// Returns the low edge of a rectangle along the drag axis
	int GetAxisOrigin(const FCanvasRect& Rect) const { return m_Axis == AXIS_VERTICAL ? Rect.GetTop() : Rect.GetLeft(); }
	// Returns the extent of a rectangle along the drag axis
	int GetAxisExtent(const FCanvasRect& Rect) const { return m_Axis == AXIS_VERTICAL ? Rect.GetHeight() : Rect.GetWidth(); }

protected:
	// Calculates the desired size from the base style brush
	virtual ivec2 CalculateDesiredSize(const FStyleSheet*, FTextProcessor*, const ivec2& LayoutSize) const override;

private:
	// Assigns the base, hovered and dragging style names for the current axis
	void ApplyAxisStyles();

	// Style used while hovered
	FHashKey m_HoveredStyleName;
	// Style used while dragging
	FHashKey m_DraggingStyleName;
	// Direction the divider moves in, assigned by the constructor
	LAxis m_Axis;
	// Mouse coordinate along the drag axis, updated while dragging
	int m_DragCoordinate = 0;
	// True while the divider is being dragged
	bool m_bDragging = false;
	// True while the mouse hovers the divider
	bool m_bHovered = false;
	// True if the divider accepts hit tests
	bool m_bInteractive = true;
	// True if an opaque backdrop is painted behind the strip
	bool m_bOpaque = false;
};
