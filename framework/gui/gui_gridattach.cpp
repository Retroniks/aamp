// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_gridattach.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_element.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIGridAttach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIGridAttach : public FGUIElement
{
	F_CLASS_DECLARE(FGUIGridAttach, FGUIElement);

public:
	FGUIGridAttach();
	~FGUIGridAttach();

	void OnProperties(const FPropertyTreeHashKey&);
	void SetSize(const ivec2& Size);

private:
	FMap<uint32, uint16> m_GridMapping;

	int m_GridCountH;
	int m_GridCountV;
	int m_GridSpacingH;
	int m_GridSpacingV;
};

F_CLASS_REGISTER(FGUIGridAttach);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIGridAttach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIGridAttach::FGUIGridAttach()
{
	m_GridCountH = 0;
	m_GridCountV = 0;
	m_GridSpacingH = 0;
	m_GridSpacingV = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUIGridAttach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIGridAttach::~FGUIGridAttach()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIGridAttach::OnProperties(const FPropertyTreeHashKey& Properties)
{
	m_GridMapping.Clear();

	Properties.GetValue("GRIDCOUNTH", m_GridCountH, 2);
	Properties.GetValue("GRIDCOUNTV", m_GridCountV, 2);
	Properties.GetValue("GRIDSPACINGH", m_GridSpacingH, 4);
	Properties.GetValue("GRIDSPACINGV", m_GridSpacingV, 4);

	F_ASSERT2(m_GridCountH > 0 && m_GridCountV > 0, "Grid count must be larger than zero");

	FPropertyTreeHashKey::LConstContainerIterator It = Properties.GetContainerIterator();
	while (It)
	{
		int GridIndex = 0;
		FString Identifier;

		(*It)->GetValue("ID", Identifier);
		(*It)->GetValue("GRIDINDEX", GridIndex);

		m_GridMapping[FHash32(Identifier)] = GridIndex;

		++It;
	}

	FGUIElement::OnProperties(Properties);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIGridAttach::SetSize(const ivec2& Size)
{
	FGUIElement::SetSize(Size);

	F_ASSERT(m_GridCountH > 0 && m_GridCountV > 0);

	int GridW = (GetSize().x - m_GridSpacingH*(m_GridCountH-1)) / m_GridCountH;
	int GridH = (GetSize().y - m_GridSpacingV*(m_GridCountV-1)) / m_GridCountV;
	int GridCountH = m_GridCountH;
	int GridCountV = m_GridCountV;
	int GridSpacingHHalf = m_GridSpacingH/2;
	int GridSpacingVHalf = m_GridSpacingV/2;
	int RectW = GetSize().x;
	int RectH = GetSize().y;

	int nChildren = m_Children.GetLength();

	for (int iChild = 0; iChild < nChildren; iChild++)
	{
		int iGrid = m_GridMapping[m_Children[iChild]->GetIdentifier()];
		int GridX = RectW * (iGrid % GridCountH) / GridCountH + GridSpacingHHalf;
		int GridY = RectH * (iGrid / GridCountH) / GridCountV + GridSpacingVHalf;

		FGUIRect Rect = FGUIRect::SizeConstruct(GridX, GridY, GridW, GridH);

		m_Children[iChild]->SetSize(ivec2(GridW, GridH));
		m_Children[iChild]->SetPosition(ivec2(GridX, GridY));
	}
}
