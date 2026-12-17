// ----------------------------------------------------------------
// File: unittest_ui_scaling.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_stylesheet.h>
#include "unittest.h"

F_CLASS_LINK(FSplitLayoutHorizontal);
F_CLASS_LINK(FSplitLayoutVertical);
F_CLASS_LINK(FFillLayout);

// ----------------------------------------------------------------
// Struct:		FScalingStyleLoader
// Description:	Supplies an empty stylesheet for geometry tests without a GPU
// ----------------------------------------------------------------
struct FScalingStyleLoader
{
	// ----------------------------------------------------------------
	// Function:	Load
	// Description:	N/A
	// ----------------------------------------------------------------
	FStyleSheet* Load(int Scale) { m_Scale = Scale; ++m_nLoads; return &m_Sheet; }

	FStyleSheet m_Sheet;
	int m_Scale = 0;
	int m_nLoads = 0;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_UIScaling
// Description:	Tests logical limits on both axes without rebuilding widget properties
// ----------------------------------------------------------------
static int FUnitTest_UIScaling()
{
	FScalingStyleLoader Loader;
	FUserInterface UI;
	if (!UI.Initialize(nullptr, nullptr, FDelegateFactory::Create<&FScalingStyleLoader::Load>(&Loader)))
		return __LINE__;

	const float32 aScales[] = { 1.0f, 1.25f, 1.5f, 2.0f, 4.0f, 1.0f };
	for (const char* pClass : { "FSplitLayoutHorizontal", "FSplitLayoutVertical" })
	{
		FSharedPtr<FCompoundWidgetLinear> Split = FWidget::New(FStringHash(pClass), &UI);
		FPropertyMapStringKey Properties;
		Properties.SetPropertyValue("bResizable", true);
		Properties.SetPropertyValue("MinSplitSize", 200);
		Properties.SetPropertyValue("SplitPercent", 0.0f);
		FPropertyMapStringKey Child;
		Child.SetPropertyValue("Class", "FFillLayout");
		Properties.SetMap("First", Child);
		Properties.SetMap("Second", Child);
		if (!Split->Setup(Properties))
			return __LINE__;

		const int Axis = FString(pClass) == "FSplitLayoutHorizontal" ? 0 : 1;
		for (float32 Scale : aScales)
		{
			UI.SetDisplayScaleOverride(Scale);
			const int EffectiveScale = FMax(1, FMath::RoundToInt32(Scale));
			if (UI.ScaleToDisplay(0) != 0 || UI.ScaleToDisplay(-4) != -UI.ScaleToDisplay(4))
				return __LINE__;
			Split->GetArranged().Rearrange();
			Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 2000, 2000));
			if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 200 * EffectiveScale)
				return __LINE__;
		}

		Properties.SetPropertyValue("MaxSplitSize", 300);
		Properties.SetPropertyValue("SplitPercent", 100.0f);
		Split->RemoveAllChildren();
		if (!Split->Setup(Properties))
			return __LINE__;
		for (float32 Scale : aScales)
		{
			UI.SetDisplayScaleOverride(Scale);
			const int EffectiveScale = FMax(1, FMath::RoundToInt32(Scale));
			Split->GetArranged().Rearrange();
			Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 2000, 2000));
			if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 300 * EffectiveScale)
				return __LINE__;
		}

		Properties.SetPropertyValue("MaxSplitPercent", 50);
		Split->RemoveAllChildren();
		if (!Split->Setup(Properties))
			return __LINE__;
		UI.SetDisplayScaleOverride(2);
		Split->GetArranged().Rearrange();
		Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 600, 600));
		if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 300)
			return __LINE__;
		Split->GetArranged().Rearrange();
		Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 10, 10));
		if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 5)
			return __LINE__;

		// Saved size overrides the percentage and is not limited by a smaller window
		Properties.SetPropertyValue("SplitSize", 250);
		Split->RemoveAllChildren();
		if (!Split->Setup(Properties))
			return __LINE__;
		for (int Extent : { 2000, 600, 2000 })
		{
			Split->GetArranged().Rearrange();
			Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, Extent, Extent));
			if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != FMin(500, Extent / 2))
				return __LINE__;

			FPropertyMapStringKey Settings;
			Split->SaveUserSettings(Settings);
			if (Settings.ReturnPropertyValue<int>("SplitSize", -1) != 250)
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("UIScaling", nullptr, FUnitTest_UIScaling);

// ----------------------------------------------------------------
// Function:	FUnitTest_UIWholeScaling
// Description:	Test initialization, override and reload boundaries
// ----------------------------------------------------------------
static int FUnitTest_UIWholeScaling()
{
	FScalingStyleLoader Loader;
	FUserInterface UI;
	UI.SetDisplayScaleOverride(1.09375f);
	if (!UI.Initialize(nullptr, nullptr, FDelegateFactory::Create<&FScalingStyleLoader::Load>(&Loader)))
		return __LINE__;
	if (UI.GetDisplayScale() != 1 || Loader.m_Scale != 1 || Loader.m_nLoads != 1)
		return __LINE__;

	for (float32 Scale : { 0.0f, -1.0f, 0.25f, 1.0f, 1.09375f, 1.25f, 1.49f })
		UI.SetDisplayScaleOverride(Scale);
	if (UI.GetDisplayScale() != 1 || Loader.m_nLoads != 1)
		return __LINE__;

	UI.SetDisplayScaleOverride(1.5f);
	if (UI.GetDisplayScale() != 2 || Loader.m_Scale != 2 || Loader.m_nLoads != 2 || UI.ScaleToDisplay(10) != 20)
		return __LINE__;
	UI.SetDisplayScaleOverride(2.49f);
	if (Loader.m_nLoads != 2)
		return __LINE__;
	UI.SetDisplayScaleOverride(2.5f);
	if (UI.GetDisplayScale() != 3 || Loader.m_Scale != 3 || Loader.m_nLoads != 3)
		return __LINE__;
	UI.SetDisplayScaleOverride(1.09375f);
	if (UI.GetDisplayScale() != 1 || Loader.m_nLoads != 4)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("UIWholeScaling", nullptr, FUnitTest_UIWholeScaling);
