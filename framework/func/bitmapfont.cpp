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
bool CBitmapFont::Load(const char *pFilename, int CharWidth, int CharHeight, int Spacing, int YOffset)
{
	if (m_Ready)
		Clear();

	m_FontSet.SetTarget(ETextureRect);

	if (!m_FontSet.Create(pFilename))
		return false;

	if (m_FontSet.GetWidth() % CharWidth || m_FontSet.GetHeight() % CharHeight)
		return false;

	m_Spacing		= Spacing;
	m_CharWidth		= CharWidth;
	m_CharHeight	= CharHeight;
	m_FontList		= g_pGLDevice->DisplayList_CreateHandles(256);

	int CharCountX = m_FontSet.GetWidth() / CharWidth;
	int CharCountY = m_FontSet.GetHeight() / CharHeight;

	g_pGLDevice->PushMatrix();

	for (int i = 0, y = 0; y < CharCountX; y++)
		for (int x = 0; x < CharCountY; x++)
		{
			int u = x * m_CharWidth;
			int v = y * m_CharHeight;

			g_pGLDevice->DisplayList_New(m_FontList + i++);

			g_pGLDevice->Begin(EPrimitive_Quads);
				g_pGLDevice->TexCoord(0, u, v);
				g_pGLDevice->Vertex(0, YOffset);

				g_pGLDevice->TexCoord(0, u, v + m_CharHeight);
				g_pGLDevice->Vertex(0, YOffset + CharHeight);

				g_pGLDevice->TexCoord(0, u + m_CharWidth, v + m_CharHeight);
				g_pGLDevice->Vertex(CharWidth, YOffset + CharHeight);

				g_pGLDevice->TexCoord(0, u + m_CharWidth, v);
				g_pGLDevice->Vertex(CharWidth, YOffset);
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
// Name:		GetStringWidth
// Description: None
// ----------------------------------------------------------------
int CBitmapFont::GetStringWidth(const CString &String) const
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Bind() const
{
	m_FontSet.Bind();
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int x, int y, const CString &Line) const
{
	Print(x, y, Line.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int x, int y, const char *pFormat, ...) const
{
	if (!pFormat || !*pFormat)
		return;

	int8 Buffer[1024];
	NFoo::StringCFormatArgList(Buffer, &pFormat);

	g_pGLDevice->PushMatrix();
	g_pGLDevice->LoadIdentityMatrix();
	g_pGLDevice->Translate(x, y, 0);
	g_pGLDevice->PushAttrib(EListBit);
	g_pGLDevice->DisplayList_SetBase(m_FontList);
	g_pGLDevice->DisplayList_Call(NFoo::StringLength(Buffer), EUnsignedByte, (uint8 *)Buffer);
	g_pGLDevice->PopAttrib();
	g_pGLDevice->PopMatrix();
}
