// ----------------------------------------------------------------
// File: preferences.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layout/ui_filllayout.h>
#include <framework/ui/widget/ui_listview.h>

// ----------------------------------------------------------------
// Class:		APreferences
// Description: N/A
// ----------------------------------------------------------------
class APreferences : public FListView
{
	F_CLASS_DECLARE(APreferences, FListView);

public:
	virtual bool Construct(const FPropertyMapStringKey&) override;
};
