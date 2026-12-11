// ----------------------------------------------------------------
// File: ui_splitlayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widget/ui_divider.h>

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

	// Create the divider widget
	virtual void Construct() override;
	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Saves dragged divider position as a percentage for persistence
	virtual void SaveUserSettings(FPropertyMapStringKey& rSettings) const override;

protected:
	// Reads the divider position back from the divider while it is being dragged
	void PullDragPosition(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect, int Thickness);
	// Clamps a raw divider position to the configured min/max and the layout bounds
	int ClampDividerPosition(int Position, int Extent, int Thickness) const;

protected:
	FSharedPtr<FDivider> m_Divider;
	FDivider::LAxis m_Axis = FDivider::AXIS_VERTICAL;
	LSplitPosition m_SplitPosition = SPLIT_FIXED;
	float32 m_FixedPercent = 50.0f;
	int m_DividerPosition = -1;
	int m_MinSplitSize = -1;
	int m_MinSplitPercent = -1;
	int m_MaxSplitSize = -1;
	int m_MaxSplitPercent = -1;
	bool m_bResizable = false;
};

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayout::Construct()
{
	LSuperClass::Construct();

	m_Divider = New<FDivider>(m_Axis);
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FSplitLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	const char* ppSplitPositionTable[] = { "fixed", "first", "second", nullptr };

	m_SplitPosition = Properties.ParseEnum("SplitPosition", ppSplitPositionTable, SPLIT_FIXED);
	m_FixedPercent = FClamp(Properties.ReturnPropertyValue<float32>("SplitPercent", 50.0f), 0.0f, 100.0f);
	m_DividerPosition = -1;
	m_MinSplitSize = Properties.ReturnPropertyValue<int>("MinSplitSize", -1);
	m_MinSplitPercent = Properties.ReturnPropertyValue<int>("MinSplitPercent", -1);
	m_MaxSplitSize = Properties.ReturnPropertyValue<int>("MaxSplitSize", -1);
	m_MaxSplitPercent = Properties.ReturnPropertyValue<int>("MaxSplitPercent", -1);
	m_bResizable = Properties.ReturnPropertyValue<bool>("bResizable", false);

	// Allow custom divider styles
	FString DividerStyle;
	if (Properties.GetPropertyValue<FString>("DividerStyle", DividerStyle))
		m_Divider->SetStyle(DividerStyle);

	m_Divider->Reset();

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
		const FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(GetUserInterface()->GetStyleSheet());
		const int Extent = m_Divider->GetAxisExtent(LayoutRect);
		const float32 Percentage = Extent > 0 && m_DividerPosition >= 0 ? m_DividerPosition * 100.0f / Extent : m_FixedPercent;
		rSettings.SetPropertyValue("SplitPercent", Percentage);
		rSettings.SetPropertyValue("SplitPosition", FString("fixed"));
	}
}

// ----------------------------------------------------------------
// Function:	PullDragPosition
// Description:	N/A
// ----------------------------------------------------------------
void FSplitLayout::PullDragPosition(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect, int Thickness)
{
	if (!m_bResizable || !m_Divider->IsDragging())
		return;

	const int Raw = m_Divider->GetDragCoordinate(pStyleSheet) - m_Divider->GetAxisOrigin(LayoutRect);

	m_DividerPosition = ClampDividerPosition(Raw, m_Divider->GetAxisExtent(LayoutRect), Thickness);
}

// ----------------------------------------------------------------
// Function:	ClampDividerPosition
// Description:	N/A
// ----------------------------------------------------------------
int FSplitLayout::ClampDividerPosition(int Position, int Extent, int Thickness) const
{
	const int MinFromPixels = m_MinSplitSize >= 0 ? GetUserInterface()->ScaleToDisplay(m_MinSplitSize) : 0;
	const int MinFromPercent = m_MinSplitPercent >= 0 ? Extent * m_MinSplitPercent / 100 : 0;

	const int EdgeMax = FMax(0, Extent - Thickness);
	const int MaxFromPixels = m_MaxSplitSize >= 0 ? FMin(GetUserInterface()->ScaleToDisplay(m_MaxSplitSize), EdgeMax) : EdgeMax;
	const int MaxFromPercent = m_MaxSplitPercent >= 0 ? FMin(Extent * m_MaxSplitPercent / 100, EdgeMax) : EdgeMax;
	const int MaxPos = FMin(MaxFromPixels, MaxFromPercent);
	const int MinPos = FMin(FMax(MinFromPixels, MinFromPercent), MaxPos);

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
	FSplitLayoutVertical();

	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};

F_CLASS_REGISTER(FSplitLayoutVertical);

// ----------------------------------------------------------------
// Function:	FSplitLayoutVertical
// Description:	N/A
// ----------------------------------------------------------------
FSplitLayoutVertical::FSplitLayoutVertical()
{
	m_Axis = FDivider::AXIS_VERTICAL;
}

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
	FCanvasRect DividerRect;

	const int Thickness = m_bResizable ? FMin(m_Divider->GetThickness(pStyleSheet), FMax(0, m_Divider->GetAxisExtent(LayoutRect))) : 0;

	// Apply any ongoing drag before the position is read below
	PullDragPosition(pStyleSheet, LayoutRect, Thickness);

	int DividerPosition = 0;

	if (m_DividerPosition >= 0)
	{
		DividerPosition = m_DividerPosition;
	}
	else
	{
		if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
			DividerPosition = FMath::RoundToInt32(LayoutRect.GetHeight() * m_FixedPercent / 100.0f);
		else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
			DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
		else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
			DividerPosition = LayoutRect.GetHeight() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;

		if (m_bResizable)
			m_DividerPosition = DividerPosition;
	}

	if (m_bResizable)
	{
		DividerPosition = ClampDividerPosition(DividerPosition, LayoutRect.GetHeight(), Thickness);

		Rect0.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition));
		Rect1.TranslateTop(DividerPosition + Thickness);

		DividerRect = LayoutRect;
		DividerRect.TranslateTop(DividerPosition);
		DividerRect.TranslateBottom(-(LayoutRect.GetHeight() - DividerPosition - Thickness));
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

	// Arranged last so it wins hit testing over the two panes
	if (m_bResizable)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Divider, DividerRect);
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FSplitLayoutHorizontal
// Description:	N/A
// ----------------------------------------------------------------
class FSplitLayoutHorizontal : public FSplitLayout
{
	F_CLASS_DECLARE(FSplitLayoutHorizontal, FSplitLayout);

public:
	FSplitLayoutHorizontal();

	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Calculate desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};

F_CLASS_REGISTER(FSplitLayoutHorizontal);

// ----------------------------------------------------------------
// Function:	FSplitLayoutHorizontal
// Description:	N/A
// ----------------------------------------------------------------
FSplitLayoutHorizontal::FSplitLayoutHorizontal()
{
	m_Axis = FDivider::AXIS_HORIZONTAL;
}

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
	FCanvasRect DividerRect;

	const int Thickness = m_bResizable ? FMin(m_Divider->GetThickness(pStyleSheet), FMax(0, m_Divider->GetAxisExtent(LayoutRect))) : 0;

	// Apply any ongoing drag before the position is read below
	PullDragPosition(pStyleSheet, LayoutRect, Thickness);

	int DividerPosition = 0;

	if (m_DividerPosition >= 0)
	{
		DividerPosition = m_DividerPosition;
	}
	else
	{
		if (m_SplitPosition == FSplitLayout::SPLIT_FIXED)
			DividerPosition = FMath::RoundToInt32(LayoutRect.GetWidth() * m_FixedPercent / 100.0f);
		else if (m_SplitPosition == FSplitLayout::SPLIT_FIRST_DECIDES)
			DividerPosition = GetChild(0)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;
		else if (m_SplitPosition == FSplitLayout::SPLIT_SECOND_DECIDES)
			DividerPosition = LayoutRect.GetWidth() - GetChild(1)->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x;

		if (m_bResizable)
			m_DividerPosition = DividerPosition;
	}

	if (m_bResizable)
	{
		DividerPosition = ClampDividerPosition(DividerPosition, LayoutRect.GetWidth(), Thickness);

		Rect0.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition));
		Rect1.TranslateLeft(DividerPosition + Thickness);

		DividerRect = LayoutRect;
		DividerRect.TranslateLeft(DividerPosition);
		DividerRect.TranslateRight(-(LayoutRect.GetWidth() - DividerPosition - Thickness));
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

	// Arranged last so it wins hit testing over the two panes
	if (m_bResizable)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Divider, DividerRect);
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
