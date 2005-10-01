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
	m_Ready = false;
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
bool CBitmapFont::Load(const char *_pFilename, int _CharWidth, int _CharHeight, int _Spacing, int _YOffset)
{
	if (m_Ready)
		Clear();

	m_FontSet.SetTarget(ETextureRect);

	if (!m_FontSet.Create(_pFilename))
		return false;

	if (m_FontSet.Width() % _CharWidth || m_FontSet.Height() % _CharHeight)
		return false;

	m_Spacing		= _Spacing;
	m_CharWidth		= _CharWidth;
	m_CharHeight	= _CharHeight;
	m_FontList		= g_pGLDevice->DisplayList_CreateHandles(256);

	int CharCountX = m_FontSet.Width() / _CharWidth;
	int CharCountY = m_FontSet.Height() / _CharHeight;

	g_pGLDevice->PushMatrix();

	for (int i = 0, y = 0; y < CharCountX; y++)
		for (int x = 0; x < CharCountY; x++)
		{
			int u = x * m_CharWidth;
			int v = y * m_CharHeight;

			g_pGLDevice->DisplayList_New(m_FontList + i++);

			g_pGLDevice->Begin(EPrimitive_Quads);
				g_pGLDevice->TexCoord(0, u, v);
				g_pGLDevice->GetVertex(0, _YOffset);

				g_pGLDevice->TexCoord(0, u, v + m_CharHeight);
				g_pGLDevice->GetVertex(0, _YOffset + _CharHeight);

				g_pGLDevice->TexCoord(0, u + m_CharWidth, v + m_CharHeight);
				g_pGLDevice->GetVertex(_CharWidth, _YOffset + _CharHeight);

				g_pGLDevice->TexCoord(0, u + m_CharWidth, v);
				g_pGLDevice->GetVertex(_CharWidth, _YOffset);
			g_pGLDevice->End();

			g_pGLDevice->Translate(m_Spacing, 0, 0);
			g_pGLDevice->DisplayList_End();
		}

	g_pGLDevice->PopMatrix();

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Clear()
{
	if (m_Ready && g_pGLDevice)
		g_pGLDevice->DisplayList_DeleteHandles(m_FontList, 256);

	m_Ready = false;
}

// ----------------------------------------------------------------
// Name:		StringWidth
// Description: None
// ----------------------------------------------------------------
int CBitmapFont::StringWidth(const CString &String) const
{
	return m_Spacing * String.Length() + (m_CharWidth - m_Spacing);
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Bind()
{
	m_FontSet.Bind();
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

	g_pGLDevice->PushMatrix();
	g_pGLDevice->LoadIdentityMatrix();
	g_pGLDevice->Translate(_x, _y, 0);
	g_pGLDevice->PushAttrib(EListBit);
	g_pGLDevice->DisplayList_SetBase(m_FontList);
	g_pGLDevice->DisplayList_Call(NFoo::StringLength(Buffer), EUnsignedByte, (uint8 *)Buffer);
	g_pGLDevice->PopAttrib();
	g_pGLDevice->PopMatrix();
}
