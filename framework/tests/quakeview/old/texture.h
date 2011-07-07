// ----------------------------------------------------------------
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __SW_TEXTURE_H__
#define __SW_TEXTURE_H__

#include <framework/func/string.h>
#include <framework/math/vector2.h>

using namespace NFramework;

//
// CTexture
//
class CTexture
{
public:
	bool			Load(const CString &Filename);

	uint16			ReadBox(const vec2 &p);
	uint16			ReadBilinear(const vec2 &p);

private:
	inline uint16	Lerp16(uint16, uint16, fp32 w);
	inline uint16	GetColor(int, int);

	uint16*			m_pData;
	uint16			m_Width;
	uint16			m_Height;
};

#endif