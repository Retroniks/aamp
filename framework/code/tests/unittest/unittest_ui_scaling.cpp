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
	FStyleSheet* Load(float32) { return &m_Sheet; }

	FStyleSheet m_Sheet;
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
		Properties.SetPropertyValue("SplitPercent", 0);
		FPropertyMapStringKey Child;
		Child.SetPropertyValue("Class", "FFillLayout");
		Properties.SetMap("First", Child);
		Properties.SetMap("Second", Child);
		if (!Split->Setup(Properties))
			return __LINE__;

		const int Axis = FString(pClass) == "FSplitLayoutHorizontal" ? 0 : 1;
		for (float32 Scale : aScales)
		{
			UI.SetDisplayScale(Scale);
			if (UI.ScaleToDisplay(0) != 0 || UI.ScaleToDisplay(-4) != -UI.ScaleToDisplay(4))
				return __LINE__;
			Split->GetArranged().Rearrange();
			Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 2000, 2000));
			if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != FMath::RoundToInt32(200 * Scale))
				return __LINE__;
		}

		Properties.SetPropertyValue("MaxSplitSize", 300);
		Properties.SetPropertyValue("SplitPercent", 100);
		if (!Split->Setup(Properties))
			return __LINE__;
		for (float32 Scale : aScales)
		{
			UI.SetDisplayScale(Scale);
			Split->GetArranged().Rearrange();
			Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 2000, 2000));
			if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != FMath::RoundToInt32(300 * Scale))
				return __LINE__;
		}

		Properties.SetPropertyValue("MaxSplitPercent", 50);
		if (!Split->Setup(Properties))
			return __LINE__;
		UI.SetDisplayScale(2);
		Split->GetArranged().Rearrange();
		Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 600, 600));
		if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 300)
			return __LINE__;
		Split->GetArranged().Rearrange();
		Split->GetArranged().ArrangeRoot(&Loader.m_Sheet, nullptr, Split, FCanvasRect(0, 0, 10, 10));
		if (Split->GetChild(0)->GetArranged().GetRect().GetDimensions()[Axis] != 5)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("UIScaling", nullptr, FUnitTest_UIScaling);
