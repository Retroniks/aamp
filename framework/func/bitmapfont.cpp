// ----------------------------------------------------------------
// File: bitmapfont.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <framework/func/string.h>
#include <framework/opengl/device.h>
#include <framework/opengl/texture.h>
#include "bitmapfont.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CBitmapFont::CBitmapFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_MemAllocated = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CBitmapFont::~CBitmapFont()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CBitmapFont::Load(const char *_pFilename, int _CharWidth, int _CharHeight, int _Spacing)
{
	if (m_MemAllocated)
		Clear();

	m_pFontSet = new CTexture;

	if (!m_pFontSet->Create(_pFilename))
		return false;

	if (m_pFontSet->Width() % _CharWidth || m_pFontSet->Height() % _CharHeight)
	{
		SafeDelete(m_pFontSet);
		return false;
	}

	m_Spacing		= _Spacing;
	m_CharWidth		= _CharWidth;
	m_CharHeight	= _CharHeight;
	m_FontList		= g_pGLDevice->DisplayList_CreateHandles(256);
	m_MemAllocated	= true;

	int  CharCountX		= m_pFontSet->Width() / _CharWidth;
	int  CharCountY		= m_pFontSet->Height() / _CharHeight;
	fp32 CharTileWidth	= 1.0f / (fp32)CharCountX;
	fp32 CharTileHeight	= 1.0f / (fp32)CharCountY;

	for (int i = 0, y = 0; y < CharCountX; y++)
		for (int x = 0; x < CharCountY; x++)
		{
			fp32 u = (fp32)x / (fp32)CharCountX;
			fp32 v = (fp32)y / (fp32)CharCountY;

			g_pGLDevice->DisplayList_New(m_FontList + i++);

			g_pGLDevice->Begin(EPrimitive_Quads);
				g_pGLDevice->TexCoord(0, u, v);
				g_pGLDevice->Vertex(0, 0);

				g_pGLDevice->TexCoord(0, u, (v + CharTileHeight));
				g_pGLDevice->Vertex(0, _CharHeight);

				g_pGLDevice->TexCoord(0, u + CharTileWidth, v + CharTileHeight);
				g_pGLDevice->Vertex(_CharWidth, _CharHeight);

				g_pGLDevice->TexCoord(0, u + CharTileWidth, v);
				g_pGLDevice->Vertex(_CharWidth, 0);
			g_pGLDevice->End();

			g_pGLDevice->Translate(m_Spacing, 0, 0);
			g_pGLDevice->DisplayList_End();
		}

	m_MemAllocated = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Clear()
{
	if (m_MemAllocated && g_pGLDevice)
	{
		SafeDelete(m_pFontSet);
		g_pGLDevice->DisplayList_DeleteHandles(m_FontList, 256);
	}

	m_MemAllocated = false;
}

// ----------------------------------------------------------------
// Name:		StringWidth
// Description: None
// ----------------------------------------------------------------
int CBitmapFont::StringWidth(const CString &String) const
{
	return m_Spacing * String.Length();// + (m_CharWidth - m_Spacing);
}

// ----------------------------------------------------------------
// Name:		PrepareForPrinting
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::PrepareForPrinting()
{
	m_pFontSet->Bind();
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int _x, int _y, const CString &_Line) const
{
	Print(_x, _y, _Line.CStr());
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int _x, int _y, const char *_pFormat, ...) const
{
	if (!_pFormat || !*_pFormat)
		return;

	int8 Buffer[1024];
	NFoo::StringCFormatArgList(Buffer, &_pFormat);

	m_pFontSet->Bind(); // FIXME

	g_pGLDevice->PushMatrix();
	g_pGLDevice->LoadIdentityMatrix();
	g_pGLDevice->Translate(_x, _y, 0);
	g_pGLDevice->PushAttrib(EListBit);
	g_pGLDevice->DisplayList_SetBase(m_FontList);
	g_pGLDevice->DisplayList_Call(NFoo::StringLength(Buffer), EUnsignedByte, (uint8 *)Buffer);
	g_pGLDevice->PopAttrib();
	g_pGLDevice->PopMatrix();
}
