// ----------------------------------------------------------------
// File: ui_common.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "ui_stylesheet.h"
#include "ui_common.h"

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
const FStyle& FCachedStyle::Get(const FStyleSheet* pStyleSheet, const FHashKey& Name) const
{
	if (m_Generation != pStyleSheet->GetGeneration() || Name != m_Name)
	{
		m_Name = Name;
		m_Generation = pStyleSheet->GetGeneration();
		m_pStyle = &pStyleSheet->FindStyle(Name);
	}

	return *m_pStyle;
}

// ----------------------------------------------------------------
// Function:	Refresh
// Description:	N/A
// ----------------------------------------------------------------
void FCachedDesiredSize::Refresh(const FStyleSheet* pStyleSheet, const ivec2& DesiredSize)
{
	m_Generation = pStyleSheet->GetGeneration();
	m_DesiredSize = DesiredSize;
	m_bDirty = false;
}

// ----------------------------------------------------------------
// Function:	IsDirty
// Description:	N/A
// ----------------------------------------------------------------
bool FCachedDesiredSize::IsDirty(const FStyleSheet* pStyleSheet) const
{
	return m_bDirty || m_Generation != pStyleSheet->GetGeneration();
}
