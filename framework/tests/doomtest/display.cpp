#include <framework/base/libc.h>
#include "tinyptc/tinyptc.h"
#include "display.h"

Display_t::Display_t()
{
	m_pPixels = 0x0;
}

Display_t::~Display_t()
{
	FDelete [] m_pPixels;
}

void Display_t::Open(int Width, int Height)
{
	ptc_open("doom technology test", Width, Height);
	m_pPixels = FNew uint32 [Width * Height];
	m_Width = Width;
	m_Height = Height;
}

void Display_t::Close()
{
	ptc_close();
}

void Display_t::Clear()
{
	FMemZero(m_pPixels, m_Width*m_Height*4);
}

void Display_t::PageFlip()
{
	ptc_update(m_pPixels);
}

void Display_t::Rect(int x0, int y0, int x1, int y1, uint32 Color)
{
	for (int y = y0; y < y1; y++)
		for (int x = x0; x < x1; x++)
			SetPixel(x, y, Color);
}
