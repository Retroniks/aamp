#include <framework/base/memory/memory.h>
#include <framework/base/math/math.h>
#include "tinyptc/tinyptc.h"
#include "display.h"

DDisplay::DDisplay()
{
	m_pPixels = 0x0;
}

DDisplay::~DDisplay()
{
}

void DDisplay::Open(int Width, int Height)
{
	ptc_open(const_cast<char*>("DOOM Technology Test"), Width, Height);
	m_pPixels = new uint32 [Width * Height];
	m_Width = Width;
	m_Height = Height;
}

void DDisplay::Close()
{
	ptc_close();
	delete [] m_pPixels;
	m_pPixels = nullptr;
}

void DDisplay::Clear()
{
	FMemory::Zero(m_pPixels, m_Width*m_Height*4);
}

void DDisplay::PageFlip()
{
	ptc_update(m_pPixels);
}

void DDisplay::Line(int startx, int starty, int endx, int endy, uint32 color)
{
	int t, distance;
	int xerr=0, yerr=0, delta_x, delta_y;
	int incx, incy;

	/* compute the distances in both directions */
	delta_x=endx-startx;
	delta_y=endy-starty;

	/* Compute the direction of the increment,
	an increment of 0 means either a horizontal or vertical
	line.
	*/
	if(delta_x>0) incx=1;
	else if(delta_x==0) incx=0;
	else incx=-1;

	if(delta_y>0) incy=1;
	else if(delta_y==0) incy=0;
	else incy=-1;

	/* determine which distance is greater */
	delta_x=FMath::Abs(delta_x);
	delta_y=FMath::Abs(delta_y);
	if(delta_x>delta_y) distance=delta_x;
	else distance=delta_y;

	/* draw the line */
	for(t=0; t<=distance+1; t++) {
		SetPixelSafe(startx, starty, color);

		xerr+=delta_x;
		yerr+=delta_y;
		if(xerr>distance) {
			xerr-=distance;
			startx+=incx;
		}
		if(yerr>distance) {
			yerr-=distance;
			starty+=incy;
		}
	}
}

void DDisplay::Rect(int x0, int y0, int x1, int y1, uint32 Color)
{
	for (int y = y0; y < y1; y++)
		for (int x = x0; x < x1; x++)
			SetPixel(x, y, Color);
}
