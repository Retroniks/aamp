// ----------------------------------------------------------------
// File: ui_splitlayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/app/cursor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui.h>

// ----------------------------------------------------------------
// Class:		FSplitLayout
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayout : public FCompoundWidgetLinear
{
	F_CLASS_DECLARE(FSplitLayout, FCompoundWidgetLinear);

public:
	enum LSplitPosition
	{
		SPLIT_FIXED,
		SPLIT_FIRST_DECIDES,
		SPLIT_SECOND_DECIDES,
	};

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint divider strip
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Saves dragged divider position as a percentage for persistence
	virtual void SaveUserSettings(FPropertyMapStringKey& rSettings) const override;

protected:
	// Returns the layout extent along the split axis
	virtual int GetDividerExtent() const pure;
	// Returns the divider thickness in pixels, derived from the brush dimensions
	virtual int GetDividerThickness(const FStyleSheet* pStyleSheet) const pure;
	// Returns the brush name to use for painting the divider strip
	virtual FHashKey GetDividerBrushName(bool bDragging) const pure;
	// Clamps a raw divider position to the configured min/max and the layout bounds
	int ClampDividerPosition(int Position, int Extent, int Thickness) const;

	LSplitPosition m_SplitPosition = SPLIT_FIXED;
	int m_FixedPercent = 50;

	FCanvasRect m_DividerRect;
	int m_DividerPosition = -1;
	int m_MinSplitSize = -1;
	int m_MinSplitPercent = -1;
	int m_MaxSplitSize = -1;
	int m_MaxSplitPercent = -1;
	bool m_bResizable = false;
	bool m_bDragging = false;
};

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	const char* ppSplitPositionTable[] = { "fixed", "first", "second" };

	m_SplitPosition = Properties.ParseEnum("SPLITPOSITION", ppSplitPositionTable, SPLIT_FIXED);
	m_FixedPercent = FClamp(Properties.ReturnPropertyValue<int>("SPLITPERCENT", 50), 0, 100);
	m_DividerPosition = -1;
	m_MinSplitSize = Properties.ReturnPropertyValue<int>("MINSPLITSIZE", -1);
	m_MinSplitPercent = Properties.ReturnPropertyValue<int>("MINSPLITPERCENT", -1);
	m_MaxSplitSize = Properties.ReturnPropertyValue<int>("MAXSPLITSIZE", -1);
	m_MaxSplitPercent = Properties.ReturnPropertyValue<int>("MAXSPLITPERCENT", -1);
	m_bResizable = Properties.ReturnPropertyValue<bool>("BRESIZABLE", false);
	m_bDragging = false;

	if (m_bResizable)
		m_Flags.Add(FLAG_SAVE_USER_SETTINGS);
	else
		m_Flags.Remove(FLAG_SAVE_USER_SETTINGS);

	return true;
}

// ----------------------------------------------------------------
// Function:	SaveUserSettings
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayout::SaveUserSettings(FPropertyMapStringKey& rSettings) const
{
	if (m_bResizable)
	{
		const int Percentage = m_DividerPosition * 100 / GetDividerExtent();
		rSettings.SetPropertyValue("SPLITPERCENT", Percentage);
		rSettings.SetPropertyValue("SPLITPOSITION", FString("fixed"));
	}
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayout::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect&, int /*PaintFlags*/) const
{
	if (m_bResizable)
		pStyleSheet->PaintBrush(pCanvas, GetDividerBrushName(m_bDragging), m_DividerRect);
}

// ----------------------------------------------------------------
// Function:	ClampDividerPosition
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayout::ClampDividerPosition(int Position, int Extent, int Thickness) const
{
	const int MinFromPixels = m_MinSplitSize >= 0 ? m_MinSplitSize : 0;
	const int MinFromPercent = m_MinSplitPercent >= 0 ? Extent * m_MinSplitPercent / 100 : 0;
	const int MinPos = FMax(MinFromPixels, MinFromPercent);

	const int EdgeMax = FMax(MinPos, Extent - Thickness);
	const int MaxFromPixels = m_MaxSplitSize >= 0 ? FMin(m_MaxSplitSize, EdgeMax) : EdgeMax;
	const int MaxFromPercent = m_MaxSplitPercent >= 0 ? FMin(Extent * m_MaxSplitPercent / 100, EdgeMax) : EdgeMax;
	const int MaxPos = FMin(MaxFromPixels, MaxFromPercent);

	return FClamp(Position, MinPos, MaxPos);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FSplitLayoutVertical
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayoutVertical : public FSplitLayout
{
	F_CLASS_DECLARE(FSplitLayoutVertical, FSplitLayout);

public:
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Called when a mouse button is clicked
	virtual bool OnMouseClick(const FInputState& InputState, int Button) override;
	// Called when a mouse button is released
	virtual bool OnMouseRelease(const FInputState& InputState, int Button) override;
	// Called when the mouse moves
	virtual bool OnMouseMove(const FInputState& InputState) override;

protected:
	// Returns the layout extent along the split axis
	virtual int GetDividerExtent() const override;
	// Returns the divider thickness in pixels, derived from the brush dimensions
	virtual int GetDividerThickness(const FStyleSheet* pStyleSheet) const override;
	// Returns the brush name to use for painting the divider strip
	virtual FHashKey GetDividerBrushName(bool bDragging) const override;
};

F_CLASS_REGISTER(FSplitLayoutVertical);

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayoutVertical::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const int nChildren = GetNumChildren();
	F_ASSERT_MSG(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int DividerPosition = 0;

	if (m_DividerPosition >= 0)
	{
		DividerPosition = m_DividerPosition;
	}
	else
	{
		if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
			DividerPosition = LayoutRect.GetHeight() * m_FixedPercent / 100;
		else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
			DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
		else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
			DividerPosition = LayoutRect.GetHeight() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;

		if (m_bResizable)
			m_DividerPosition = DividerPosition;
	}

	if (m_bResizable)
	{
		const int Thickness = GetDividerThickness(pStyleSheet);
		DividerPosition = ClampDividerPosition(DividerPosition, LayoutRect.GetHeight(), Thickness);

		Rect0.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition));
		Rect1.TranslateTop(DividerPosition + Thickness);

		m_DividerRect = LayoutRect;
		m_DividerRect.TranslateTop(DividerPosition);
		m_DividerRect.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition - Thickness));
	}
	else
	{
		Rect0.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition));
		Rect1.TranslateTop(DividerPosition);
	}

	if (nChildren > 0)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSplitLayoutVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = GetNumChildren();
	ivec2 DesiredSize(0, 0);

	if (nChildren > 0)
		DesiredSize += GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	if (nChildren > 1)
	{
		const ivec2 ChildDesiredSize = GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x = FMax(DesiredSize.x, ChildDesiredSize.x);
		DesiredSize.y += ChildDesiredSize.y;
	}

	return DesiredSize;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutVertical::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	if (m_bResizable && InputState.IsDown(F_INPUT_MOUSE_0) && m_DividerRect.Overlaps(InputState.GetMousePosition()))
	{
		m_bDragging = true;

		Repaint();
		GetUserInterface()->LockFocus(GetThis());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutVertical::OnMouseRelease(const FInputState& /*InputState*/, int /*Button*/)
{
	if (m_bDragging)
	{
		m_bDragging = false;

		Repaint();
		GetUserInterface()->UnlockFocus(GetThis());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutVertical::OnMouseMove(const FInputState& InputState)
{
	if (m_bDragging)
	{
		const FCanvasRect LayoutRect = m_Arranged.GetRect();
		const int NewPosition = ClampDividerPosition(InputState.GetMousePosition().y - LayoutRect.GetTop(), LayoutRect.GetHeight(), m_DividerRect.GetHeight());

		if (NewPosition != m_DividerPosition)
		{
			m_DividerPosition = NewPosition;
			Rearrange();
		}

		GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_NS);
		return true;
	}

	if (m_bResizable && m_DividerRect.Overlaps(InputState.GetMousePosition()))
		GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_NS);

	return false;
}
// ----------------------------------------------------------------
// Function:	GetDividerExtent
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayoutVertical::GetDividerExtent() const
{
	return m_Arranged.GetRect().GetHeight();
}

// ----------------------------------------------------------------
// Function:	GetDividerThickness
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayoutVertical::GetDividerThickness(const FStyleSheet* pStyleSheet) const
{
	const int h = pStyleSheet->FindBrush("SPLITDIVIDER.HORIZONTAL").GetHeight();
	return h > 0 ? FMax(1, h) : 0;
}

// ----------------------------------------------------------------
// Function:	GetDividerBrushName
// Description:	N/A
// ----------------------------------------------------------------
FHashKey FSplitLayoutVertical::GetDividerBrushName(bool bDragging) const
{
	return bDragging ? FHashKey("SPLITDIVIDER.HORIZONTAL.DRAGGING") : FHashKey("SPLITDIVIDER.HORIZONTAL");
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FSplitLayoutHorizontal
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayoutHorizontal : public FSplitLayout
{
	F_CLASS_DECLARE(FSplitLayoutHorizontal, FSplitLayout);

public:
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Called when a mouse button is clicked
	virtual bool OnMouseClick(const FInputState& InputState, int Button) override;
	// Called when a mouse button is released
	virtual bool OnMouseRelease(const FInputState& InputState, int Button) override;
	// Called when the mouse moves
	virtual bool OnMouseMove(const FInputState& InputState) override;

protected:
	// Returns the layout extent along the split axis
	virtual int GetDividerExtent() const override;
	// Returns the divider thickness in pixels, derived from the brush dimensions
	virtual int GetDividerThickness(const FStyleSheet* pStyleSheet) const override;
	// Returns the brush name to use for painting the divider strip
	virtual FHashKey GetDividerBrushName(bool bDragging) const override;
};

F_CLASS_REGISTER(FSplitLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayoutHorizontal::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const int nChildren = GetNumChildren();
	F_ASSERT_MSG(nChildren <= 2, "A split layout cannot have more than two children");

	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect Rect0 = LayoutRect;
	FCanvasRect Rect1 = LayoutRect;

	int DividerPosition = 0;

	if (m_DividerPosition >= 0)
	{
		DividerPosition = m_DividerPosition;
	}
	else
	{
		if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
			DividerPosition = LayoutRect.GetWidth() * m_FixedPercent / 100;
		else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
			DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;
		else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
			DividerPosition = LayoutRect.GetWidth() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;

		if (m_bResizable)
			m_DividerPosition = DividerPosition;
	}

	if (m_bResizable)
	{
		const int Thickness = GetDividerThickness(pStyleSheet);
		DividerPosition = ClampDividerPosition(DividerPosition, LayoutRect.GetWidth(), Thickness);

		Rect0.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition));
		Rect1.TranslateLeft(DividerPosition + Thickness);

		m_DividerRect = LayoutRect;
		m_DividerRect.TranslateLeft(DividerPosition);
		m_DividerRect.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition - Thickness));
	}
	else
	{
		Rect0.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition));
		Rect1.TranslateLeft(DividerPosition);
	}

	if (nChildren > 0)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(0), Rect0);
	if (nChildren > 1)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetChild(1), Rect1);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSplitLayoutHorizontal::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = GetNumChildren();
	ivec2 DesiredSize(0, 0);

	if (nChildren > 0)
		DesiredSize += GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	if (nChildren > 1)
	{
		const ivec2 ChildDesiredSize = GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		DesiredSize.x += ChildDesiredSize.x;
		DesiredSize.y = FMax(DesiredSize.y, ChildDesiredSize.y);
	}

	return DesiredSize;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutHorizontal::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	if (m_bResizable && InputState.IsDown(F_INPUT_MOUSE_0) && m_DividerRect.Overlaps(InputState.GetMousePosition()))
	{
		m_bDragging = true;

		Repaint();
		GetUserInterface()->LockFocus(GetThis());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutHorizontal::OnMouseRelease(const FInputState& /*InputState*/, int /*Button*/)
{
	if (m_bDragging)
	{
		m_bDragging = false;

		Repaint();
		GetUserInterface()->UnlockFocus(GetThis());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayoutHorizontal::OnMouseMove(const FInputState& InputState)
{
	if (m_bDragging)
	{
		const FCanvasRect LayoutRect = m_Arranged.GetRect();
		const int NewPosition = ClampDividerPosition(InputState.GetMousePosition().x - LayoutRect.GetLeft(), LayoutRect.GetWidth(), m_DividerRect.GetWidth());

		if (NewPosition != m_DividerPosition)
		{
			m_DividerPosition = NewPosition;
			Rearrange();
		}

		GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_EW);
		return true;
	}

	if (m_bResizable && m_DividerRect.Overlaps(InputState.GetMousePosition()))
		GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_EW);

	return false;
}

// ----------------------------------------------------------------
// Function:	GetDividerExtent
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayoutHorizontal::GetDividerExtent() const
{
	return m_Arranged.GetRect().GetWidth();
}

// ----------------------------------------------------------------
// Function:	GetDividerThickness
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayoutHorizontal::GetDividerThickness(const FStyleSheet* pStyleSheet) const
{
	const int w = pStyleSheet->FindBrush("SPLITDIVIDER.VERTICAL").GetWidth();
	return w > 0 ? FMax(1, w) : 0;
}

// ----------------------------------------------------------------
// Function:	GetDividerBrushName
// Description:	N/A
// ----------------------------------------------------------------
FHashKey FSplitLayoutHorizontal::GetDividerBrushName(bool bDragging) const
{
	return bDragging ? FHashKey("SPLITDIVIDER.VERTICAL.DRAGGING") : FHashKey("SPLITDIVIDER.VERTICAL");
}
