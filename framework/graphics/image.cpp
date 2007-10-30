// ----------------------------------------------------------------
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/external/pnglite/pnglite.h>

#include <framework/base/stream.h>
#include "image.h"

static uintr PNGReadCallback(void* output, size_t size, size_t numel, void* pStream)
{
	return ((NFramework::CInputStream*)pStream)->Read(output, size * numel);
}

// ----------------------------------------------------------------
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::CImage()
{

}

// ----------------------------------------------------------------
// Name:		~CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::~CImage()
{

}

// ----------------------------------------------------------------
// Name:		Fill
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::Fill(int Color)
{

}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::Load(CInputStream &Stream)
{
	if (Stream.GetDataFormat() == "png")
	{
		png_t png;

		png_init(0, 0);
		png_open(&png, PNGReadCallback, &Stream);
		png_
	}

	return false;
}
