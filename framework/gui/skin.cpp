// ----------------------------------------------------------------
// File: skin.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/base/stream.h>
#include <framework/base/propertyfile.h>
#include <framework/graphics/graphics.h>
#include "skin.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSkin::CSkin()
{
	m_Loaded = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSkin::~CSkin()
{
	m_Components.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CSkin::Load(CInputStream &Stream)
{
	CPropertyFile File;
	CPropertyContainer Container;

	if (!File.ReadText(Stream, Container))
		return false;

	CString SkinTexture;
	CString FontTexture;

	Container.GetValue("SkinTexture", SkinTexture);
	Container.GetValue("FontTexture", FontTexture);

	// Create skin texture
	m_Skin.SetTarget(CTexture::TARGET_TEXTURE_RECT);

	if (!m_Skin.Create(SkinTexture))
		return false;

	m_Skin.SetFilter(CTexture::FILTER_NEAREST, CTexture::FILTER_NEAREST);

	// Create font
	if (!m_Font.Load(FontTexture, 8, 11, 6, 2))
		return false;

	m_PropertyContainer = Container.GetContainer("Components");

	/*
	int RequiredSectionRead = 0;

	for (int i = 0; i < Skin.GetNumProperties(); i++)
	{
		const CSMLProperty &n = Skin.GetProperty(i);

		if (n.GetName() == "skinimage")
		{
			if (n.GetNumValues() != 1)
			{
				CLog::Write("  'SkinImage' should have one parameter\n");
				return false;
			}

			m_Skin.SetTarget(CTexture::TARGET_TEXTURE_RECT);

			if (!m_Skin.Create(n.GetValue(0)))
				return false;

			m_Skin.SetFilter(CTexture::FILTER_NEAREST, CTexture::FILTER_NEAREST);

			RequiredSectionRead |= 1;
		}
		else if (n.GetName() == "fontimage")
		{
			if (n.GetNumValues() != 1)
			{
				CLog::Write("  'FontImage' should have one parameter\n");
				return false;
			}

			if (!m_Font.Load(n.GetValue(0).GetPointer(), 8, 11, 6, 2))
				return false;

			RequiredSectionRead |= 2;
		}
		else if (n.GetName() == "components")
		{
			RequiredSectionRead |= 4;
			ReadComponents(n);
		}
	}

	if (RequiredSectionRead != 7)
	{
		CLog::Write("  Not all required sections was specified\n");
		return false;
	}
*/
	m_Loaded = true;

	return true;
}
// ----------------------------------------------------------------
// Name:		ReadComponents
// Description: None
// ----------------------------------------------------------------
bool CSkin::ReadComponents(const CSMLProperty &Components)
{
	/*
	// For each Component section
	for (int i = 0; i < Components.GetNumProperties(); i++)
	{
		const CSMLProperty &Component = Components.GetProperty(i);

		CSkinComponent *pComponent = new CSkinComponent;

		pComponent->m_Name = Component.GetName();

		// For each attribute in a component
		for (int j = 0; j < Component.GetNumProperties(); j++)
		{
			const CSMLProperty &Attribute = Component.GetProperty(j);

			if (Attribute.GetName() == "coords")
			{
				// Num Coords should be a multiple of 4
				if (Attribute.GetNumValues() & 3)
				{
					CLog::Write("  Wrong number of parameters to 'Coords'");
					return false;
				}

				pComponent->m_SubComponents.SetLength(Attribute.GetNumValues() >> 2);

				for (int k = 0; k < Attribute.GetNumValues(); k += 4)
				{
					int l = k>>2;

					pComponent->m_SubComponents[l].u0 = Attribute.GetValue(k  ).GetInt();
					pComponent->m_SubComponents[l].v0 = Attribute.GetValue(k+1).GetInt();
					pComponent->m_SubComponents[l].u1 = Attribute.GetValue(k+2).GetInt();
					pComponent->m_SubComponents[l].v1 = Attribute.GetValue(k+3).GetInt();
				}
			}
			else if (Attribute.GetName() == "params")
			{
				pComponent->m_Params.SetLength(Attribute.GetNumValues());

				for (int k = 0; k < Attribute.GetNumValues(); k++)
					pComponent->m_Params[k] = Attribute.GetValue(k).GetInt();;
			}
			else if (Attribute.GetName() == "tileparamsh")
			{
				if (Attribute.GetNumValues() != 1)
				{
					CLog::Write("  Wrong number of parameters to 'TileParamsH'");
					return false;
				}

				pComponent->m_TileHOffset = Attribute.GetValue(0).GetInt();
			}
			else if (Attribute.GetName() == "tileparamsv")
			{
				if (Attribute.GetNumValues() != 1)
				{
					CLog::Write("  Wrong number of parameters to 'TileParamsV'");
					return false;
				}

				pComponent->m_TileVOffset = Attribute.GetValue(0).GetInt();
			}
		}

		m_Components.InsertLast(pComponent);
	}
	*/

	return true;
}

// ----------------------------------------------------------------
// Name:		GetComponent
// Description: None
// ----------------------------------------------------------------
CSkinComponent* CSkin::GetComponent(const char *pName) const
{
	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->GetName() == pName)
			return m_Components[i];

	return 0x0;
}

// ----------------------------------------------------------------
// Name:		DrawComponent
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawComponent(const CSkinComponent *pComponent, int iSubComponent, int x, int y) const
{
	DrawComponent(pComponent, iSubComponent, ivec2(x, y));
}

// ----------------------------------------------------------------
// Name:		DrawComponent
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawComponent(const CSkinComponent *pComponent, int iSubComponent, const ivec2 &Position) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponent( iSubComponent );

	int w = c.GetWidth();
	int h = c.GetHeight();

	NGraphics::QuickDrawRect(Position.x, Position.y, Position.x + w, Position.y + h, c.u0, c.v0, c.u1, c.v1);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentH
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentH(const CSkinComponent *pComponent, int iSubComponent, int x, int y, int w) const
{
	DrawTiledComponentH(pComponent, iSubComponent, ivec2(x, y), w);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentH
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentH(const CSkinComponent *pComponent, int iSubComponent, const ivec2 &Position, int w) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponent( iSubComponent );

	int x = Position.x;
	int y = Position.y;
	int h = c.GetHeight();
	int cw = pComponent->m_TileHOffset;

	// Start and end parts
	if (cw)
	{
		NGraphics::QuickDrawRect(x, y, x + cw, y + h, c.u0, c.v0, c.u0 + cw, c.v1);
		NGraphics::QuickDrawRect(x + w - cw, y, x + w, y + h, c.u1 - cw, c.v0, c.u1, c.v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = x + cw;
	int Left = w - 2*cw;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NGraphics::QuickDrawRect(Start, y, Start + BlockSize, y + h, c.u0 + cw, c.v0, c.u0 + cw + BlockSize, c.v1);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentV
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentV(const CSkinComponent *pComponent, int iSubComponent, int x, int y, int h) const
{
	DrawTiledComponentV(pComponent, iSubComponent, ivec2(x, y), h);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentV
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentV(const CSkinComponent *pComponent, int iSubComponent, const ivec2 &Position, int h) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponent( iSubComponent );

	int x = Position.x;
	int y = Position.y;
	int w = c.GetWidth();
	int ch = pComponent->m_TileVOffset;

	// Start and end parts
	if (ch)
	{
		NGraphics::QuickDrawRect(x, y, x + w, y + ch, c.u0, c.v0, c.u1, c.v0 + ch);
		NGraphics::QuickDrawRect(x, y + h - ch, x + w, y + h, c.u0, c.v1 - ch, c.u1, c.v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = y + ch;
	int Left = h - 2*ch;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NGraphics::QuickDrawRect(x, Start, x + w, Start + BlockSize, c.u0, c.v0 + ch, c.u1, c.v0 + ch + BlockSize);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponent
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponent(const CSkinComponent *pComponent, int iSubComponent, const ivec2 &Position, const ivec2 &Size) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponent( iSubComponent );

	int x = Position.x;
	int y = Position.y;
	int w = Size.x;
	int h = Size.y;
	int cw = pComponent->m_TileHOffset;
	int ch = pComponent->m_TileVOffset;

	// Start and end parts
	if (cw && ch)
	{
		NGraphics::QuickDrawRect(x, y, x + cw, y + ch, c.u0, c.v0, c.u0 + cw, c.v0 + ch);
		NGraphics::QuickDrawRect(x + w - cw, y, x + w, y + ch, c.u1 - cw, c.v0, c.u1, c.v0 + ch);

		NGraphics::QuickDrawRect(x, y + h - ch, x + cw, y + h, c.u0, c.v1 - ch, c.u0 + cw, c.v1);
		NGraphics::QuickDrawRect(x + w - cw, y + h - ch, x + w, y + h, c.u1 - cw, c.v1 - ch, c.u1, c.v1);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = c.u1 - c.u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			NGraphics::QuickDrawRect(Start, y, Start + BlockSize, y + ch, c.u0 + cw, c.v0, c.u0 + cw + BlockSize, c.v0 + ch);
			NGraphics::QuickDrawRect(Start, y + h - ch, Start + BlockSize, y + h, c.u0 + cw, c.v1 - ch, c.u0 + cw + BlockSize, c.v1);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Vertical tile
	{
		int Start = y + ch;
		int Left = h - 2*ch;
		int MaxBlockSize = c.v1 - c.v0 - 2*ch;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			NGraphics::QuickDrawRect(x, Start, x + cw, Start + BlockSize, c.u0, c.v0 + ch, c.u0 + cw, c.v0 + ch + BlockSize);
			NGraphics::QuickDrawRect(x + w - cw, Start, x + w, Start + BlockSize, c.u1 - cw, c.v0 + ch, c.u1, c.v0 + ch + BlockSize);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		NGraphics::QuickDrawRect(	x + cw, y + ch, x + w - cw, y + h - ch,
								c.u0 + cw, c.v0 + ch, c.u1 - cw, c.v1 - ch);
	}
}
