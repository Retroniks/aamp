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
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CSkin::CImage::CImage() : m_Valid(false)
{
}

// ----------------------------------------------------------------
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CSkin::CImage::CImage(const vec4 &Rect) : m_Valid(true)
{
	u0 = (int)Rect.x;
	v0 = (int)Rect.y;
	u1 = (int)Rect.z;
	v1 = (int)Rect.w;
}

// ----------------------------------------------------------------
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CSkin::CImage::CImage(const vec4 &Rect, const vec2 &BorderSize) : m_Valid(true)
{
	u0 = (int)Rect.x;
	v0 = (int)Rect.y;
	u1 = (int)Rect.z;
	v1 = (int)Rect.w;

	m_BorderSize.x = (int)BorderSize.x;
	m_BorderSize.y = (int)BorderSize.y;
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::Draw(int x, int y) const
{
	Draw(ivec2(x, y));
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::Draw(const ivec2 &Position) const
{
	if (!m_Valid)
		return;

	int w = GetWidth();
	int h = GetHeight();

	NGraphics::QuickDrawRect(Position.x, Position.y, Position.x + w, Position.y + h, u0, v0, u1, v1);
}

// ----------------------------------------------------------------
// Name:		DrawTiledH
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::DrawTiledH(int x, int y, int w) const
{
	DrawTiledH(ivec2(x, y), w);
}

// ----------------------------------------------------------------
// Name:		DrawTiledH
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::DrawTiledH(const ivec2 &Position, int w) const
{
	if (!m_Valid)
		return;

	int x = Position.x;
	int y = Position.y;
	int h = GetHeight();
	int cw = m_BorderSize.x;

	// Start and end parts
	if (cw)
	{
		NGraphics::QuickDrawRect(x, y, x + cw, y + h, u0, v0, u0 + cw, v1);
		NGraphics::QuickDrawRect(x + w - cw, y, x + w, y + h, u1 - cw, v0, u1, v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = x + cw;
	int Left = w - 2*cw;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NGraphics::QuickDrawRect(Start, y, Start + BlockSize, y + h, u0 + cw, v0, u0 + cw + BlockSize, v1);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ----------------------------------------------------------------
// Name:		DrawTiledV
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::DrawTiledV(int x, int y, int h) const
{
	DrawTiledV(ivec2(x, y), h);
}

// ----------------------------------------------------------------
// Name:		DrawTiledV
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::DrawTiledV(const ivec2 &Position, int h) const
{
	if (!m_Valid)
		return;

	int x = Position.x;
	int y = Position.y;
	int w = GetWidth();
	int ch = m_BorderSize.y;

	// Start and end parts
	if (ch)
	{
		NGraphics::QuickDrawRect(x, y, x + w, y + ch, u0, v0, u1, v0 + ch);
		NGraphics::QuickDrawRect(x, y + h - ch, x + w, y + h, u0, v1 - ch, u1, v1);
	}

	// Draw the middle as parts of max 16 pixel wide blocks
	int Start = y + ch;
	int Left = h - 2*ch;

	while (Left > 0)
	{
		int BlockSize = Min(16, Left);

		NGraphics::QuickDrawRect(x, Start, x + w, Start + BlockSize, u0, v0 + ch, u1, v0 + ch + BlockSize);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ----------------------------------------------------------------
// Name:		DrawTiled
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::CImage::DrawTiled(const ivec2 &Position, const ivec2 &Size) const
{
	if (!m_Valid)
		return;

	int x = Position.x;
	int y = Position.y;
	int w = Size.x;
	int h = Size.y;
	int cw = m_BorderSize.x;
	int ch = m_BorderSize.y;

	// Start and end parts
	if (cw && ch)
	{
		NGraphics::QuickDrawRect(x, y, x + cw, y + ch, u0, v0, u0 + cw, v0 + ch);
		NGraphics::QuickDrawRect(x + w - cw, y, x + w, y + ch, u1 - cw, v0, u1, v0 + ch);

		NGraphics::QuickDrawRect(x, y + h - ch, x + cw, y + h, u0, v1 - ch, u0 + cw, v1);
		NGraphics::QuickDrawRect(x + w - cw, y + h - ch, x + w, y + h, u1 - cw, v1 - ch, u1, v1);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			NGraphics::QuickDrawRect(Start, y, Start + BlockSize, y + ch, u0 + cw, v0, u0 + cw + BlockSize, v0 + ch);
			NGraphics::QuickDrawRect(Start, y + h - ch, Start + BlockSize, y + h, u0 + cw, v1 - ch, u0 + cw + BlockSize, v1);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Vertical tile
	{
		int Start = y + ch;
		int Left = h - 2*ch;
		int MaxBlockSize = v1 - v0 - 2*ch;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			NGraphics::QuickDrawRect(x, Start, x + cw, Start + BlockSize, u0, v0 + ch, u0 + cw, v0 + ch + BlockSize);
			NGraphics::QuickDrawRect(x + w - cw, Start, x + w, Start + BlockSize, u1 - cw, v0 + ch, u1, v0 + ch + BlockSize);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		NGraphics::QuickDrawRect(x + cw, y + ch, x + w - cw, y + h - ch, u0 + cw, v0 + ch, u1 - cw, v1 - ch);
	}
}
















// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
NFramework::CSkin::CSkin()
{
	m_Loaded = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
NFramework::CSkin::~CSkin()
{
	m_Components.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool NFramework::CSkin::Load(CInputStream &Stream)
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

	m_ComnponentsContainer = Container.GetContainer("Components");
	m_Loaded = true;

	// Load required components
	vec4 MouseCursorRect;
	m_ComnponentsContainer.GetValue("MouseCursor", MouseCursorRect);
	m_MouseCursorImage = CImage(MouseCursorRect);

	return true;
}

// ----------------------------------------------------------------
// Name:		DrawMouseCursor
// Description: None
// ----------------------------------------------------------------
void NFramework::CSkin::DrawMouseCursor(const ivec2 &Position)
{
	m_MouseCursorImage.Draw(Position);
}

// ----------------------------------------------------------------
// Name:		GetComponent
// Description: None
// ----------------------------------------------------------------
CSkinComponent* NFramework::CSkin::GetComponent(const char *pName) const
{
	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->GetName() == pName)
			return m_Components[i];

	return 0x0;
}
