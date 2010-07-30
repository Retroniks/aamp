#ifndef DISPLAY_H
#define DISPLAY_H

#include <framework/base/base.h>

class DDisplay
{
public:
	DDisplay();
	~DDisplay();

	void Open(int Width, int Height);
	void Close();

	void Clear();
	void PageFlip();

	void Line(int x0, int y0, int x1, int y1, uint32 Color);
	void Rect(int x0, int y0, int x1, int y1, uint32 Color);

	F_FORCEINLINE void SetPixel(int x, int y, uint32 Color)
	{
		m_pPixels[y*m_Width+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, uint32 Color)
	{
		if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
			m_pPixels[y*m_Width+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, int r, int g, int b)
	{
		SetPixelSafe(x, y, b | (g<<8) | (r<<16));
	}

	F_FORCEINLINE int GetWidth() const { return m_Width; }
	F_FORCEINLINE int GetHeight() const { return m_Height; }
	F_FORCEINLINE uint32* GetBuffer() const { return m_pPixels; }

private:
	uint32* m_pPixels;
	uint32 m_Width;
	uint32 m_Height;
};

#endif
