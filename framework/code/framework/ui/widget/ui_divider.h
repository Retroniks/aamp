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
		AXIS_VERTICAL,		// Moves vertically with horizontal strip (FDivider.Vertical)
		AXIS_HORIZONTAL,	// Moves horizontally with vertical strip (FDivider.Horizontal)
	};

	FDivider(LAxis Axis = AXIS_VERTICAL);
	~FDivider() = default;

	// Applies the axis styles, which the base class would otherwise overwrite
	virtual void Construct() override;
	// Paints the strip, preceded by an opaque backdrop when one is enabled
	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect& Rect, int PaintFlags) const override;
	// Returns true if the position is within the strip and the divider is interactive
	virtual bool OnHitTest(const ivec2& Position) const override;
	// Begin dragging
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Finish dragging
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Drive the drag and request the resize cursor
	virtual bool OnMouseMove(const FInputState&) override;

	// Set the drag axis and the matching style and dragging brush
	void SetAxis(LAxis Axis);
	// Cancel any drag
	void Reset();
	// Enable or disable hit testing without hiding the strip
	void SetInteractive(bool bInteractive) { m_bInteractive = bInteractive; }
	// Paint an opaque backdrop behind the strip, for dividers on a transparent surface
	void SetOpaque(bool bOpaque) { m_bOpaque = bOpaque; }
	// Returns the drag axis
	LAxis GetAxis() const { return m_Axis; }
	// Returns the coordinate along the drag axis where the divider including margin starts, only valid while dragging
	int GetDragCoordinate(const FStyleSheet*) const;
	// Returns the space the divider takes along the drag axis, including margin, border and padding
	int GetThickness(const FStyleSheet*) const;
	// Returns the coordinate of a position along the drag axis
	int GetAxisCoordinate(const ivec2& Position) const { return m_Axis == AXIS_VERTICAL ? Position.y : Position.x; }
	// Returns the low edge of a rectangle along the drag axis
	int GetAxisOrigin(const FCanvasRect& Rect) const { return m_Axis == AXIS_VERTICAL ? Rect.GetTop() : Rect.GetLeft(); }
	// Returns the extent of a rectangle along the drag axis
	int GetAxisExtent(const FCanvasRect& Rect) const { return m_Axis == AXIS_VERTICAL ? Rect.GetHeight() : Rect.GetWidth(); }
	// Returns true while the divider is being dragged
	bool IsDragging() const { return m_bDragging; }

protected:
	// Calculates the desired size from the style brush
	virtual ivec2 CalculateDesiredSize(const FStyleSheet*, FTextProcessor*, const ivec2& LayoutSize) const override;

private:
	// Returns the thickness of the style brush along the drag axis
	int GetBrushThickness(const FStyleSheet*) const;
	// Assigns the style and the dragging brush for the current axis
	void ApplyAxisStyles();

private:
	// Brush painted instead of the style brush while dragging
	FHashKey m_BrushDragging;
	// Direction the divider moves in, assigned by the constructor
	LAxis m_Axis;
	// Mouse coordinate along the drag axis, updated while dragging
	int m_DragCoordinate = 0;
	// Distance along the drag axis from the start of the strip to where it was grabbed
	int m_GrabOffset = 0;
	// True while the divider is being dragged
	bool m_bDragging = false;
	// True if the divider accepts hit tests
	bool m_bInteractive = true;
	// True if an opaque backdrop is painted behind the strip
	bool m_bOpaque = false;
};
