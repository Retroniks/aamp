// ----------------------------------------------------------------
// File: ui_util.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/delegate.h>
#include "ui_compoundwidget.h"

// ----------------------------------------------------------------
// Class:		FWidgetTraverser
// Description: Utility class for widget traversal
// ----------------------------------------------------------------
template <typename T>
class FWidgetTraverser
{
protected:
	typedef FDelegate1<const FSharedPtr<T>&> LDelegate;

	void Traverse(const FSharedPtr<FWidget>& Widget, LDelegate OnWidget) const
	{
		if (Widget->IsClass<T>())
			OnWidget(Widget);

		FSharedPtr<FCompoundWidget> CompoundWidget = FDynamicCast<FCompoundWidget>(Widget);
		if (CompoundWidget)
		{
			FArray< FSharedPtr<FWidget> > Children;
			CompoundWidget->GetChildren(Children);

			for (int i = 0; i < Children.GetLength(); i++)
				Traverse(Children[i], OnWidget);
		}
	}
};
