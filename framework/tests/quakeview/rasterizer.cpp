#include <framework/base/cpu/v128util.h>
#include <framework/base/random.h>
#include "rasterizer.h"

uint32 Color;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	QRasterizer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
QRasterizer::QRasterizer(QFramebuffer Framebuffer) : m_Framebuffer(Framebuffer)
{
	m_ViewportMul = v128_Load(Framebuffer.m_Width*0.5f, Framebuffer.m_Height*-0.5f, 1.0f, 1.0f);
	m_ViewportAdd = v128_Load(Framebuffer.m_Width*0.5f, Framebuffer.m_Height*0.5f, 0.0f, 0.0f);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~QRasterizer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
QRasterizer::~QRasterizer()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetModelViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::SetModelViewMatrix(const mat4& Mat)
{
	m_ModelViewMat = Mat;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::SetProjectionMatrix(const mat4& Mat)
{
	m_ProjMat = Mat;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RasterBegin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::RasterBegin()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RasterEnd
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::RasterEnd()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RasterFace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::RasterFace(vec3* pV, vec2* pUV, int nV)
{
	const fp32 NearPlane = -10.0f;

	static vec4 V4[RASTER_FACE_MAXVERTICES];

	bint bNeedClip = false;
	bint bInvisible = true;

	// Transform
	for (int i = 0; i < nV; i++)
	{
		V4[i] = m_ModelViewMat * vec4(pV[i]);

		bint bBehindNearPlane = V4[i].z > NearPlane;
		bNeedClip |= bBehindNearPlane;
		bInvisible &= bBehindNearPlane;
	}

	// Reject
	if (bInvisible)
		return;

	// Clip
	if (bNeedClip)
	{
		static vec4 V4Clip[RASTER_FACE_MAXVERTICES];
		int nVClip;

		ClipFace(NearPlane, V4, nV, V4Clip, nVClip);

		FMemCopy(V4, V4Clip, sizeof(vec4)*nVClip);
		nV = nVClip;
	}

	// Project
	for (int i = 0; i < nV; i++)
	{
		V4[i] = m_ProjMat * V4[i];
		V4[i].v = v128_NormalizeW(V4[i].v);
	}

	// Backface cull
	fp32 EdgeX0 = V4[0].x - V4[1].x;
	fp32 EdgeY0 = V4[0].y - V4[1].y;
	fp32 EdgeX1 = V4[0].x - V4[nV-1].x;
	fp32 EdgeY1 = V4[0].y - V4[nV-1].y;

	if (EdgeX0 * EdgeY1 - EdgeY0 * EdgeX1 > -1e-4f)
		return;

	// Viewport transform
	v128 ViewportMul = m_ViewportMul;
	v128 ViewportAdd = m_ViewportAdd;

	for (int i = 0; i < nV; i++)
		V4[i].v = v128_MAdd(V4[i].v, ViewportMul, ViewportAdd);

	// Rasterize
	vec3 n = NormalizeSafe(Cross(pV[1]-pV[0], pV[2]-pV[0]));
	Color = 0xff000000;
	Color |= FClamp(int((n.x*0.5f+0.5f)*255), 0, 255);
	Color |= FClamp(int((n.y*0.5f+0.5f)*255), 0, 255)<<8;
	Color |= FClamp(int((n.z*0.5f+0.5f)*255), 0, 255)<<16;

	for (int i = 1; i < nV - 1; i++)
		ScanTriangle2(V4, V4+i, V4+i+1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ScanTriangle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::ScanTriangle(const vec4* pV0, const vec4* pV1, const vec4* pV2)
{
	const fp32 Epsilon = 1e-1f;

	const vec4* pTopVertex = pV0;
	const vec4* pMiddleVertex = pV1;
	const vec4* pBottomVertex = pV2;

	// Sort in increasing y order
	if (pTopVertex->y > pMiddleVertex->y)
	{
		FSwap(pTopVertex, pMiddleVertex);
	}
	if (pTopVertex->y > pBottomVertex->y)
	{	
		FSwap(pTopVertex, pBottomVertex);
	}
	if (pMiddleVertex->y > pBottomVertex->y)
	{
		FSwap(pMiddleVertex, pBottomVertex);
	}

	fp32 InvDeltaY20 = pBottomVertex->y - pTopVertex->y;
	if (InvDeltaY20 < Epsilon)
		return;

	InvDeltaY20 = 1.0f / InvDeltaY20;
	fp32 InvDeltaY21 = pBottomVertex->y - pMiddleVertex->y;
	fp32 InvDeltaY10 = pMiddleVertex->y - pTopVertex->y;

	fp32 EdgeX0 = pTopVertex->x - pBottomVertex->x;
	fp32 EdgeY0 = pTopVertex->y - pBottomVertex->y;
	fp32 EdgeX1 = pMiddleVertex->x - pTopVertex->x;
	fp32 EdgeY1 = pMiddleVertex->y - pTopVertex->y;

	bool bRightAligned = EdgeX0 * EdgeY1 - EdgeY0 * EdgeX1 > 0;

	fp32 DeltaY10 = InvDeltaY10; // Note, m_InvDeltaY10 is not yet inversed
	fp32 InvScanlineLength;
	fp32 XSlopeA;
	fp32 XSlopeB;
	int MinY;
	int MaxY;

	int FramebufferWidth = m_Framebuffer.m_Width;
	int FramebufferHeight = m_Framebuffer.m_Height;
	uint32* pFramebuffer = m_Framebuffer.m_pBuf;

	fp32 ScanlineStart;
	fp32 ScanlineEnd;

	// Upper sub-triangle
	if (InvDeltaY10 > Epsilon)
	{
		InvDeltaY10 = 1.0f / InvDeltaY10;

		if (bRightAligned)
		{
			XSlopeA = (pBottomVertex->x - pTopVertex->x) * InvDeltaY20;
			XSlopeB = (pMiddleVertex->x - pTopVertex->x) * InvDeltaY10;
		}
		else
		{
			XSlopeA = (pMiddleVertex->x - pTopVertex->x) * InvDeltaY10;
			XSlopeB = (pBottomVertex->x - pTopVertex->x) * InvDeltaY20;
		}

		MinY = (int)ceil(pTopVertex->y);
		MaxY = (int)ceil(pMiddleVertex->y);

		ScanlineStart = pTopVertex->x;
		ScanlineEnd = ScanlineStart;

		if (MinY < 0)
		{
			ScanlineStart -= MinY*XSlopeA;
			ScanlineEnd -= MinY*XSlopeB;
			MinY = 0;
		}
		if (MaxY >= FramebufferHeight)
			MaxY = FramebufferHeight-1;

		// Rasterize all scanlines
		for (int y = MinY; y <= MaxY; y++)
		{
			InvScanlineLength = 1.0f / (ScanlineEnd - ScanlineStart);

			int MinX = (int)ceil(ScanlineStart);
			int MaxX = (int)ceil(ScanlineEnd);

			if (MinX > MaxX)
				F_BREAKPOINT;

			if (MinX < 0)
				MinX = 0;
			if (MaxX >= FramebufferWidth)
				MaxX = FramebufferWidth-1;

			for (int x = MinX; x <= MaxX; x++)
			{
				pFramebuffer[y * FramebufferWidth + x] = Color;
			}

			ScanlineStart += XSlopeA;
			ScanlineEnd += XSlopeB;
		}
	}

	// Lower sub-triangle
	if (0 && InvDeltaY21 > Epsilon)
	{
		InvDeltaY21 = 1.0f / InvDeltaY21;

		if (bRightAligned)
		{
			XSlopeA = (pBottomVertex->x - pTopVertex->x) * InvDeltaY20;
			XSlopeB = (pBottomVertex->x - pMiddleVertex->x) * InvDeltaY21;

			ScanlineStart = pTopVertex->x + XSlopeA * DeltaY10;
			ScanlineEnd = pMiddleVertex->x;
		}
		else
		{
			XSlopeA = (pBottomVertex->x - pMiddleVertex->x) * InvDeltaY21;
			XSlopeB = (pBottomVertex->x - pTopVertex->x) * InvDeltaY20;

			ScanlineStart = pMiddleVertex->x;
			ScanlineEnd = pTopVertex->x + XSlopeB * DeltaY10;
		}

		MinY = (int)ceil(pMiddleVertex->y);
		MaxY = (int)ceil(pBottomVertex->y);

		if (MinY < 0)
		{
			ScanlineStart -= MinY*XSlopeA;
			ScanlineEnd -= MinY*XSlopeB;
			MinY = 0;
		}
		if (MaxY >= FramebufferHeight)
			MaxY = FramebufferHeight-1;

		// Rasterize all scanlines
		for (int y = MinY; y <= MaxY; y++)
		{
			InvScanlineLength = 1.0f / (ScanlineEnd - ScanlineStart);

			int MinX = (int)ceil(ScanlineStart);
			int MaxX = (int)ceil(ScanlineEnd);

			if (MinX < 0)
				MinX = 0;
			if (MaxX >= FramebufferWidth)
				MaxX = FramebufferWidth-1;

			for (int x = MinX; x <= MaxX; x++)
			{
				pFramebuffer[y * FramebufferWidth + x] = Color;
			}

			ScanlineStart += XSlopeA;
			ScanlineEnd += XSlopeB;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ScanTriangle2
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::ScanTriangle2(const vec4* pV0, const vec4* pV1, const vec4* pV2)
{
	// 28.4 fixed-point coordinates
	const int Y1 = FRoundInt(16.0f * pV0->y);
	const int Y2 = FRoundInt(16.0f * pV2->y);
	const int Y3 = FRoundInt(16.0f * pV1->y);

	const int X1 = FRoundInt(16.0f * pV0->x);
	const int X2 = FRoundInt(16.0f * pV2->x);
	const int X3 = FRoundInt(16.0f * pV1->x);

	// Deltas
	const int DX12 = X1 - X2;
	const int DX23 = X2 - X3;
	const int DX31 = X3 - X1;

	const int DY12 = Y1 - Y2;
	const int DY23 = Y2 - Y3;
	const int DY31 = Y3 - Y1;

	// Fixed-point deltas
	const int FDX12 = DX12 << 4;
	const int FDX23 = DX23 << 4;
	const int FDX31 = DX31 << 4;

	const int FDY12 = DY12 << 4;
	const int FDY23 = DY23 << 4;
	const int FDY31 = DY31 << 4;

	// Bounding rectangle
	int minx = (FMin(X1, X2, X3) + 0xF) >> 4;
	int maxx = (FMax(X1, X2, X3) + 0xF) >> 4;
	int miny = (FMin(Y1, Y2, Y3) + 0xF) >> 4;
	int maxy = (FMax(Y1, Y2, Y3) + 0xF) >> 4;

	minx = FClamp(minx, 0, m_Framebuffer.m_Width-1);
	maxx = FClamp(maxx, 0, m_Framebuffer.m_Width-1);
	miny = FClamp(miny, 0, m_Framebuffer.m_Height-1);
	maxy = FClamp(maxy, 0, m_Framebuffer.m_Height-1);

	// Block size, standard 8x8 (must be power of two)
	const int q = 8;

	// Start in corner of 8x8 block
	minx &= ~(q - 1);
	miny &= ~(q - 1);

	int stride = m_Framebuffer.m_Width*4;
	uint32* colorBuffer = m_Framebuffer.m_pBuf;
	(char*&)colorBuffer += miny * stride;

	// Half-edge constants
	int C1 = DY12 * X1 - DX12 * Y1;
	int C2 = DY23 * X2 - DX23 * Y2;
	int C3 = DY31 * X3 - DX31 * Y3;

	// Correct for fill convention
	if(DY12 < 0 || (DY12 == 0 && DX12 > 0)) C1++;
	if(DY23 < 0 || (DY23 == 0 && DX23 > 0)) C2++;
	if(DY31 < 0 || (DY31 == 0 && DX31 > 0)) C3++;

	// Loop through blocks
	for(int y = miny; y < maxy; y += q)
	{
		for(int x = minx; x < maxx; x += q)
		{
			// Corners of block
			int x0 = x << 4;
			int x1 = (x + q - 1) << 4;
			int y0 = y << 4;
			int y1 = (y + q - 1) << 4;

			// Evaluate half-space functions
			bool a00 = C1 + DX12 * y0 - DY12 * x0 > 0;
			bool a10 = C1 + DX12 * y0 - DY12 * x1 > 0;
			bool a01 = C1 + DX12 * y1 - DY12 * x0 > 0;
			bool a11 = C1 + DX12 * y1 - DY12 * x1 > 0;
			int a = (a00 << 0) | (a10 << 1) | (a01 << 2) | (a11 << 3);

			bool b00 = C2 + DX23 * y0 - DY23 * x0 > 0;
			bool b10 = C2 + DX23 * y0 - DY23 * x1 > 0;
			bool b01 = C2 + DX23 * y1 - DY23 * x0 > 0;
			bool b11 = C2 + DX23 * y1 - DY23 * x1 > 0;
			int b = (b00 << 0) | (b10 << 1) | (b01 << 2) | (b11 << 3);

			bool c00 = C3 + DX31 * y0 - DY31 * x0 > 0;
			bool c10 = C3 + DX31 * y0 - DY31 * x1 > 0;
			bool c01 = C3 + DX31 * y1 - DY31 * x0 > 0;
			bool c11 = C3 + DX31 * y1 - DY31 * x1 > 0;
			int c = (c00 << 0) | (c10 << 1) | (c01 << 2) | (c11 << 3);

			// Skip block when outside an edge
			if(a == 0x0 || b == 0x0 || c == 0x0) continue;

			unsigned int *buffer = colorBuffer;

			// Accept whole block when totally covered
			if(a == 0xF && b == 0xF && c == 0xF)
			{
				for(int iy = 0; iy < q; iy++)
				{
					for(int ix = x; ix < x + q; ix++)
					{
						buffer[ix] = Color; // Green
					}

					(char*&)buffer += stride;
				}
			}
			else // Partially covered block
			{
				int CY1 = C1 + DX12 * y0 - DY12 * x0;
				int CY2 = C2 + DX23 * y0 - DY23 * x0;
				int CY3 = C3 + DX31 * y0 - DY31 * x0;

				for(int iy = y; iy < y + q; iy++)
				{
					int CX1 = CY1;
					int CX2 = CY2;
					int CX3 = CY3;

					for(int ix = x; ix < x + q; ix++)
					{
						if(CX1 > 0 && CX2 > 0 && CX3 > 0)
						{
							buffer[ix] = Color; // Blue
						}

						CX1 -= FDY12;
						CX2 -= FDY23;
						CX3 -= FDY31;
					}

					CY1 += FDX12;
					CY2 += FDX23;
					CY3 += FDX31;

					(char*&)buffer += stride;
				}
			}
		}

		(char*&)colorBuffer += q * stride;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClipFace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::ClipFace(fp32 NearClip, vec4* pVIn, int nVIn, vec4* pVOut, int& nVOut)
{
	const int iEdgeVertices[] = { 0, 1, 2, 0 };

	bool bVInfront[RASTER_FACE_MAXVERTICES];

	for (int i = 0; i < nVIn; i++)
		bVInfront[i] = pVIn[i].z < NearClip;

	nVOut = 0;

	for (int i = 0; i < nVIn; i++)
	{
		F_ASSERT(nVOut < RASTER_FACE_MAXVERTICES);

		int iV0 = i;
		int iV1 = (i+1)%nVIn;
		
		bool bV0Infront = bVInfront[iV0];
		bool bV1Infront = bVInfront[iV1];

		if (bV0Infront && bV1Infront)
		{
			pVOut[nVOut++] = pVIn[iV0];			
		}
		else if (bV0Infront && !bV1Infront)
		{
			vec4 v0 = pVIn[iV0];
			vec4 v1 = pVIn[iV1];

			vec4 p;
			p.x = v1.x + (v0.x - v1.x) * (NearClip - v1.z) / (v0.z - v1.z);
			p.y = v1.y + (v0.y - v1.y) * (NearClip - v1.z) / (v0.z - v1.z);
			p.z = NearClip;
			p.w = 1.0f;

			pVOut[nVOut++] = v0;			
			pVOut[nVOut++] = p;			
		}
		else if (!bV0Infront && bV1Infront)
		{
			vec4 v0 = pVIn[iV0];
			vec4 v1 = pVIn[iV1];

			vec4 p;
			p.x = v0.x + (v1.x - v0.x) * (NearClip - v0.z) / (v1.z - v0.z);
			p.y = v0.y + (v1.y - v0.y) * (NearClip - v0.z) / (v1.z - v0.z);
			p.z = NearClip;
			p.w = 1.0f;

			pVOut[nVOut++] = p;			
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ScanTriangle3
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void QRasterizer::ScanTriangle3(const vec4* pV0, const vec4* pV1, const vec4* pV2)
{
	float y1 = pV0->y;
	float y2 = pV2->y;
	float y3 = pV1->y;

	float x1 = pV0->x;
	float x2 = pV2->x;
	float x3 = pV1->x;

	// Bounding rectangle
	int minx = (int)FMin(x1, x2, x3);
	int maxx = (int)FMax(x1, x2, x3);
	int miny = (int)FMin(y1, y2, y3);
	int maxy = (int)FMax(y1, y2, y3);

	minx = FClamp(minx, 0, m_Framebuffer.m_Width-1);
	maxx = FClamp(maxx, 0, m_Framebuffer.m_Width-1);
	miny = FClamp(miny, 0, m_Framebuffer.m_Height-1);
	maxy = FClamp(maxy, 0, m_Framebuffer.m_Height-1);

	int stride = m_Framebuffer.m_Width*4;
	uint32* colorBuffer = m_Framebuffer.m_pBuf;
	(char*&)colorBuffer += miny * stride;

	// Scan through bounding rectangle
	for(int y = miny; y < maxy; y++)
	{
		for(int x = minx; x < maxx; x++)
		{
			// When all half-space functions positive, pixel is in triangle
			if((x1 - x2) * (y - y1) - (y1 - y2) * (x - x1) > 0 &&
				(x2 - x3) * (y - y2) - (y2 - y3) * (x - x2) > 0 &&
				(x3 - x1) * (y - y3) - (y3 - y1) * (x - x3) > 0)
			{
				colorBuffer[x] = 0x00FFFFFF; // White
			}
		}

		(char*&)colorBuffer += stride;
	}
}
