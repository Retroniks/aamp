// ----------------------------------------------------------------
// File: skin.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/func/configreader.h>
#include <framework/opengl/opengl.h>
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
bool CSkin::Load(NFoo::CInputStream &Stream)
{
	CConfigReader Reader;

	Reader.Read(Stream);

	int RequiredSectionRead = 0;

	for (int i = 0; i < Reader.GetNumSections(); i++)
	{
		const CConfigSection &s = Reader.GetSection(i);

		if (s.GetName() == "skinimage")
		{
			if (s.GetNumValues() != 1)
			{
				CLog::Write("  'SkinImage' should have one parameter\n");
				return false;
			}

			m_Skin.SetTarget(CTexture::ETarget_TextureRect);

			if (!m_Skin.Create(s.GetValue(0)))
				return false;

			m_Skin.SetFilter(CTexture::EFilter_Nearest, CTexture::EFilter_Nearest);

			RequiredSectionRead |= 1;
		}
		else if (s.GetName() == "fontimage")
		{
			if (s.GetNumValues() != 1)
			{
				CLog::Write("  'FontImage' should have one parameter\n");
				return false;
			}

			if (!m_Font.Load(s.GetValue(0).GetPointer(), 8, 11, 6, 2))
				return false;

			RequiredSectionRead |= 2;
		}
		else if (s.GetName() == "components")
		{
			RequiredSectionRead |= 4;
			ReadComponenets(s);
		}
	}

	if (RequiredSectionRead != 7)
	{
		CLog::Write("  Not all required sections was specified\n");
		return false;
	}

	m_Loaded = true;

	return true;
}
// ----------------------------------------------------------------
// Name:		ReadComponents
// Description: None
// ----------------------------------------------------------------
bool CSkin::ReadComponenets(const CConfigSection &Componenets)
{
	// For each componenet section
	for (int i = 0; i < Componenets.GetNumSections(); i++)
	{
		const CConfigSection &Componenet = Componenets.GetSection(i);

		CSkinComponent *pComponenet = new CSkinComponent;

		pComponenet->m_Name = Componenet.GetName();

		// For each attribute in a component
		for (int j = 0; j < Componenet.GetNumSections(); j++)
		{
			const CConfigSection &Attribute = Componenet.GetSection(j);

			if (Attribute.GetName() == "coords")
			{
				// Num Coords should be a multiple of 4
				if (Attribute.GetNumValues() & 3)
				{
					CLog::Write("  Wrong number of parameters to 'Coords'");
					return false;
				}

				pComponenet->m_SubComponents.SetLength(Attribute.GetNumValues() >> 2);

				for (int k = 0; k < Attribute.GetNumValues(); k += 4)
				{
					int l = k>>2;

					pComponenet->m_SubComponents[l].u0 = Attribute.GetValue(k  ).ToInt();
					pComponenet->m_SubComponents[l].v0 = Attribute.GetValue(k+1).ToInt();
					pComponenet->m_SubComponents[l].u1 = Attribute.GetValue(k+2).ToInt();
					pComponenet->m_SubComponents[l].v1 = Attribute.GetValue(k+3).ToInt();
				}
			}
			else if (Attribute.GetName() == "params")
			{
				pComponenet->m_Params.SetLength(Attribute.GetNumValues());

				for (int k = 0; k < Attribute.GetNumValues(); k++)
					pComponenet->m_Params[k] = Attribute.GetValue(k).ToInt();;
			}
			else if (Attribute.GetName() == "tileparamsh")
			{
				if (Attribute.GetNumValues() != 1)
				{
					CLog::Write("  Wrong number of parameters to 'TileParamsH'");
					return false;
				}

				pComponenet->m_TileHOffset = Attribute.GetValue(0).ToInt();
			}
			else if (Attribute.GetName() == "tileparamsv")
			{
				if (Attribute.GetNumValues() != 1)
				{
					CLog::Write("  Wrong number of parameters to 'TileParamsV'");
					return false;
				}

				pComponenet->m_TileVOffset = Attribute.GetValue(0).ToInt();
			}
		}

		m_Components.InsertLast(pComponenet);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		GetComponent
// Description: None
// ----------------------------------------------------------------
CSkinComponent* CSkin::GetComponent(const int8 *pName)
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
void CSkin::DrawComponent(const CSkinComponent *pComponent, int iSubComponenet, int x, int y) const
{
	DrawComponent(pComponent, iSubComponenet, ivec2(x, y));
}

// ----------------------------------------------------------------
// Name:		DrawComponent
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawComponent(const CSkinComponent *pComponent, int iSubComponenet, const ivec2 &Position) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponenet( iSubComponenet );

	int w = c.GetWidth();
	int h = c.GetHeight();

	NOpenGL::QuickDrawRect(Position.x, Position.y, Position.x + w, Position.y + h, c.u0, c.v0, c.u1, c.v1);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentH
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentH(const CSkinComponent *pComponent, int iSubComponenet, int x, int y, int w) const
{
	DrawTiledComponentH(pComponent, iSubComponenet, ivec2(x, y), w);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentH
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentH(const CSkinComponent *pComponent, int iSubComponenet, const ivec2 &Position, int w) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponenet( iSubComponenet );

	int x = Position.x;
	int y = Position.y;
	int h = c.GetHeight();
	int sw = pComponent->m_TileHOffset;

	// Start and end parts
	if (sw)
	{
		NOpenGL::QuickDrawRect(x, y, x + sw, y + h, c.u0, c.v0, c.u0 + sw, c.v1);
		NOpenGL::QuickDrawRect(x + w - sw, y, x + w, y + h, c.u1 - sw, c.v0, c.u1, c.v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = x + sw;
	int Left = w - 2*sw;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NOpenGL::QuickDrawRect(Start, y, Start + BlockSize, y + h, c.u0 + sw, c.v0, c.u0 + sw + BlockSize, c.v1);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentV
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentV(const CSkinComponent *pComponent, int iSubComponenet, int x, int y, int h) const
{
	DrawTiledComponentV(pComponent, iSubComponenet, ivec2(x, y), h);
}

// ----------------------------------------------------------------
// Name:		DrawTiledComponentV
// Description: None
// ----------------------------------------------------------------
void CSkin::DrawTiledComponentV(const CSkinComponent *pComponent, int iSubComponenet, const ivec2 &Position, int h) const
{
	if (!pComponent)
		return;

	const CSkinComponent::CComponent &c = pComponent->GetSubComponenet( iSubComponenet );

	int x = Position.x;
	int y = Position.y;
	int w = c.GetWidth();
	int sh = pComponent->m_TileVOffset;

	// Start and end parts
	if (sh)
	{
		NOpenGL::QuickDrawRect(x, y, x + w, y + sh, c.u0, c.v0, c.u1, c.v0 + sh);
		NOpenGL::QuickDrawRect(x, y + h - sh, x + w, y + h, c.u0, c.v1 - sh, c.u1, c.v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = y + sh;
	int Left = h - 2*sh;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NOpenGL::QuickDrawRect(x, Start, x + w, Start + BlockSize, c.u0, c.v0 + sh, c.u1, c.v0 + sh + BlockSize);

		Left -= BlockSize;
		Start += BlockSize;
	}
}
