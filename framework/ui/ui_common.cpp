// ----------------------------------------------------------------
// File: ui_common.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ui_stylesheet.h"
#include "ui_common.h"

// ----------------------------------------------------------------
// Function:	Get
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FCachedStyle::Get(const FStyleSheet* pStyleSheet, const FHashKey& Name) const
{
	if (!m_pStyle || pStyleSheet != m_pStyleSheet || Name != m_Name)
	{
		m_Name = Name;
		m_pStyleSheet = pStyleSheet;
		m_pStyle = &pStyleSheet->FindStyle(Name);
	}

	return *m_pStyle;
}
