#include <allegro.h>
#include <foo/func/bitmap.h>
#include <foo/func/filestream.h>
#include <framework/math/math.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/math/vector4.h>
#include <framework/math/mat4.h>
#include <framework/func/func.h>
#include <framework/func/timer.h>
#include <framework/func/string.h>
#include <framework/func/staticvector.h>

#include "texture.h"

using namespace NFramework;

#define ENABLE_ZBUFFER
//#define ENABLE_CLIPPING
#define ENABLE_BILINEAR

BITMAP *g_pScreenBuffer;

const fp32 Epsilon = 0.00001f;

//
// CSWRenderer
//
class CSWRenderer
{
	enum
	{
		EMaxConvexPolygonVertices = 16
	};

	//
	// TInterpolator
	//
	template <typename T>
	class TInterpolator
	{
	public:
		inline void AdvanceX()
		{
			m_C += m_ScanlineSlope;
		}

		inline void AdvanceY()
		{
			m_A += m_SlopeA;
			m_B += m_SlopeB;
		}

		inline void CalcScanlineSlope(fp32 InvT)
		{
			m_ScanlineSlope = (m_B - m_A) * InvT;
		}

		T	m_A, m_B, m_C;
		T	m_SlopeA, m_SlopeB;
		T	m_ScanlineSlope;
	};

	//
	// CVertex
	//
	class CVertex
	{
	public:
		CVertex() { }
		CVertex(const vec4 &Pos, const vec2 &TexCoord) : m_Position(Pos), m_TexCoord(TexCoord) { }

		vec4			m_Position;
		vec2			m_TexCoord;
	};

	typedef TVector<CVertex> CVertexList;

public:
	bool				Init();

	void				SetViewport(int32, int32);
	void				SetPerspectiveProjection(fp32 zNear, fp32 zFar, fp32 FOV);

	void				ClearZBuffer();
	void				DrawTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	void				LookAt(const vec3 &Pos, const vec3 &ViewPos, const vec3 &Up);

	void				SetTexture0(CTexture *_pTexture) { m_pTexture0 = _pTexture; }

	mat4				m_ModelViewMatrix;

private:
	void				ProjectTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	void				RasterizePolygon(const CVertexList &ConvexPolygon);
	void				RasterizeTriangle(vec3 *pPoint0, vec3 *pPoint1, vec3 *pPoint2, vec2 *pUV0, vec2 *pUV1, vec2 *pUV2);

    bool				ClipTriangle(CVertexList &, const vec4 &c0, const vec4 &c1, const vec4 &c2,
													const vec4 &h0, const vec4 &h1, const vec4 &h2,
													const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	CVertexList			ClipX(const CVertexList &ConvexPolygon);
	CVertexList			ClipY(const CVertexList &ConvexPolygon);
	CVertexList			ClipZ(const CVertexList &ConvexPolygon);

	CTexture*			m_pTexture0;

	vec2				m_HalfViewport;
	ivec2				m_Viewport;
	mat4				m_ProjectionMatrix;
	mat4				m_ModelViewProjectionMatrix;

	fp32**				m_pZBuffer;

	// Clipper Internals
	CVertexList			m_ClippedPolygon;
	int8				m_aClassification[EMaxConvexPolygonVertices];

	// Rasterizer Internals
	int16				m_MinY, m_MaxY;

	fp32				m_XSlopeA, m_XSlopeB;
	fp32				m_ScanlineStart, m_ScanlineEnd;
	fp32				m_InvDeltaY10, m_InvDeltaY20, m_InvDeltaY21;

	TInterpolator<vec2>	m_Tex0Interpolator;
	TInterpolator<fp32>	m_ZInterpolator;

	bool				m_RightAligned;
};

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CSWRenderer::Init()
{
	SetPerspectiveProjection(1, 1024, 90);

	m_ModelViewMatrix.ConstructIdentity();

	return true;
}

// ----------------------------------------------------------------
// Name:		SetViewport
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::SetViewport(int32 Width, int32 Height)
{
	m_Viewport.x = Width;
	m_Viewport.y = Height;
	m_HalfViewport.x = Width * 0.5f;
	m_HalfViewport.y = Height * 0.5f;

	// Allocate Z-Buffer
	m_pZBuffer = new fp32* [Height];

	for (int i = 0; i < Height; i++)
		m_pZBuffer[i] = new fp32 [Width];
}

// ----------------------------------------------------------------
// Name:		SetPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::SetPerspectiveProjection(fp32 zNear, fp32 zFar, fp32 FOV)
{
	fp32 Aspect = 4.0f / 3.0f;
	fp32 f = 1.0f / NFoo::tan(FOV * 0.5 * PI / 180);

	m_ProjectionMatrix[0][0] = f / Aspect;
	m_ProjectionMatrix[1][0] = 0;
	m_ProjectionMatrix[2][0] = 0;
	m_ProjectionMatrix[3][0] = 0;

	m_ProjectionMatrix[0][1] = 0;
	m_ProjectionMatrix[1][1] = f;
	m_ProjectionMatrix[2][1] = 0;
	m_ProjectionMatrix[3][1] = 0;

	m_ProjectionMatrix[0][2] = 0;
	m_ProjectionMatrix[1][2] = 0;
	m_ProjectionMatrix[2][2] = (zFar + zNear) / (zNear - zFar);
	m_ProjectionMatrix[3][2] = 2 * zFar * zNear / (zNear - zFar);

	m_ProjectionMatrix[0][3] = 0;
	m_ProjectionMatrix[1][3] = 0;
	m_ProjectionMatrix[2][3] = -1;
	m_ProjectionMatrix[3][3] = 0;
}

// ----------------------------------------------------------------
// Name:		ClearZBuffer
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::ClearZBuffer()
{
	for (int y = 0; y < m_Viewport.y; y++)
		NFoo::MemorySet(m_pZBuffer[y], 0, m_Viewport.x << 2);

	/*
	for (int y = 0; y < m_Viewport.y; y++)
		for (int x = 0; x < m_Viewport.x; x++)
			m_pZBuffer[y][x] = -1000;
	*/
}
/*
// ----------------------------------------------------------------
// Name:		ClipConvexPolygon
// Description: None
// ----------------------------------------------------------------
TVector<CVertex> CSWRenderer::ClipConvexPolygon(const TVector<CVertex> &ConvexPolygon, const vec3 &PlaneOrigin, const vec3 &PlaneNormal)
{
	int NumInFront = 0;
	TStaticVector<int> InFront(_ConvexPolygon.Length());

	for (int i = 0; i < _ConvexPolygon.Length(); i++)
	{
		if (NMath::PointInFrontOfPlane(_ConvexPolygon[i].m_Position, _PlaneOrigin, _PlaneNormal))
		{
			InFront[i] = true;
			NumInFront++;
		}
		else
			InFront[i] = false;
	}

	//
	TVector<CVertex> ConvexPolygon;

	if (NumInFront == _ConvexPolygon.Length())
		return _ConvexPolygon;
	else if (NumInFront == 0)
		return ConvexPolygon;

	//
	vec3 IntersectionPoint;
	fp32 Weight;

	// Edges
	for (int i = 0; i < _ConvexPolygon.Length(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % _ConvexPolygon.Length();

		if (InFront[i0] + InFront[i1] == 2)
		{
			ConvexPolygon.InsertLast(_ConvexPolygon[i0]);
		}
		else if (NMath::LinePlaneIntersectionTest(_ConvexPolygon[i0].m_Position, _ConvexPolygon[i1].m_Position, _PlaneOrigin, _PlaneNormal, IntersectionPoint, Weight))
		{
			if (InFront[i0])
				ConvexPolygon.InsertLast(_ConvexPolygon[i0]);

			ConvexPolygon.InsertLast(CVertex(IntersectionPoint, NMath::Lerp(_ConvexPolygon[i0].m_TexCoord, _ConvexPolygon[i1].m_TexCoord, Weight)));
		}
	}

	return ConvexPolygon;
}*/

// ----------------------------------------------------------------
// Name:		DrawTriangle
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::DrawTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2)
{
	ProjectTriangle(v0 * m_ModelViewMatrix, v1 * m_ModelViewMatrix, v2 * m_ModelViewMatrix, uv0, uv1, uv2);
}
/*
// ----------------------------------------------------------------
// Name:		ClipX
// Description: None
// ----------------------------------------------------------------
CSWRenderer::CVertexList CSWRenderer::ClipX(const CVertexList &_ConvexPolygon)
{
	static vec3 a,b;
	static vec2 s,t;

	if (_ConvexPolygon.Empty())
		return _ConvexPolygon;

	CVertexList ClippedPoly;
	uint8 PolygonClassification = 0;

	for (int i = _ConvexPolygon.Length() - 1; i >= 0; i--)
	{
		if (_ConvexPolygon[i].m_Position.x < -1.0f)
		{
			m_aClassification[i] = -1;
			PolygonClassification |= 1;
		}
		else if (_ConvexPolygon[i].m_Position.x > 1.0f)
		{
			m_aClassification[i] = 1;
			PolygonClassification |= 2;
		}
		else
		{
			m_aClassification[i] = 0;
			PolygonClassification |= 4;
		}
	}

	if (PolygonClassification == 4)
		return _ConvexPolygon;
	else if (PolygonClassification == 1 || PolygonClassification == 2)
		return ClippedPoly;

    // Edges
	for (int i = 0; i < _ConvexPolygon.Length(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % _ConvexPolygon.Length();

		a = _ConvexPolygon[i0].m_Position;
		b = _ConvexPolygon[i1].m_Position;
		s = _ConvexPolygon[i0].m_TexCoord;
		t = _ConvexPolygon[i1].m_TexCoord;

		// Edge inside
		if (m_aClassification[i0] == 0 && m_aClassification[i1] == 0)
		{
			ClippedPoly.InsertLast(CVertex(a, s));
		}
		// Out Right
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 - a.x) / ab.x;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*ab, s + w*(t-s)));
		}
		// Out Left
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 + a.x) / -ab.x;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*ab, s + w*(t-s)));
		}
		// In Right
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (a.x - 1) / -ab.x;

			ClippedPoly.InsertLast(CVertex(a + w*ab, s + w*(t-s)));
		}
		// In Left
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (-a.x - 1) / ab.x;

			ClippedPoly.InsertLast(CVertex(a + w*ab, s + w*(t-s)));
		}
		// In Left, Out Right
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 x  = 1.0 / ab.x;
			fp32 w0 = (-a.x - 1) * x;
			fp32 w1 = (1 - a.x) * x;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
		// In Right, Out Left
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;	
			fp32 x  = -1.0 / ab.x;
			fp32 w0 = (a.x - 1) * x;
			fp32 w1 = (1 + a.x) * x;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
	}

	return ClippedPoly;
}

// ----------------------------------------------------------------
// Name:		ClipY
// Description: None
// ----------------------------------------------------------------
CSWRenderer::CVertexList CSWRenderer::ClipY(const CVertexList &_ConvexPolygon)
{
	static vec3 a,b;
	static vec2 s,t;

	if (_ConvexPolygon.Empty())
		return _ConvexPolygon;

	CVertexList ClippedPoly;
	uint8 PolygonClassification = 0;

	for (int i = _ConvexPolygon.Length() - 1; i >= 0; i--)
	{
		if (_ConvexPolygon[i].m_Position.y < -1.0f)
		{
			m_aClassification[i] = -1;
			PolygonClassification |= 1;
		}
		else if (_ConvexPolygon[i].m_Position.y > 1.0f)
		{
			m_aClassification[i] = 1;
			PolygonClassification |= 2;
		}
		else
		{
			m_aClassification[i] = 0;
			PolygonClassification |= 4;
		}
	}

	if (PolygonClassification == 4)
		return _ConvexPolygon;
	else if (PolygonClassification == 1 || PolygonClassification == 2)
		return ClippedPoly;

    // Edges
	for (int i = 0; i < _ConvexPolygon.Length(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % _ConvexPolygon.Length();

		a = _ConvexPolygon[i0].m_Position;
		b = _ConvexPolygon[i1].m_Position;
		s = _ConvexPolygon[i0].m_TexCoord;
		t = _ConvexPolygon[i1].m_TexCoord;

		if (m_aClassification[i0] == 0 && m_aClassification[i1] == 0)
		{
			ClippedPoly.InsertLast(CVertex(a, s));
		}
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 - a.y) / ab.y;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 + a.y) / -ab.y;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (a.y - 1) / -ab.y;

			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (-a.y - 1) / ab.y;

			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 y  = 1.0 / ab.y;
			fp32 w0 = (-a.y - 1) * y;
			fp32 w1 = (1 - a.y) * y;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;	
			fp32 y  = -1.0 / ab.y;
			fp32 w0 = (a.y - 1) * y;
			fp32 w1 = (1 + a.y) * y;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
	}

	return ClippedPoly;
}

// ----------------------------------------------------------------
// Name:		ClipZ
// Description: None
// ----------------------------------------------------------------
CSWRenderer::CVertexList CSWRenderer::ClipZ(const CVertexList &_ConvexPolygon)
{
	static vec3 a,b;
	static vec2 s,t;

	if (_ConvexPolygon.Empty())
		return _ConvexPolygon;

	CVertexList ClippedPoly;
	uint8 PolygonClassification = 0;

	for (int i = _ConvexPolygon.Length() - 1; i >= 0; i--)
	{
		if (_ConvexPolygon[i].m_Position.z < -1.0f)
		{
			m_aClassification[i] = -1;
			PolygonClassification |= 1;
		}
		else if (_ConvexPolygon[i].m_Position.z > 1.0f)
		{
			m_aClassification[i] = 1;
			PolygonClassification |= 2;
		}
		else
		{
			m_aClassification[i] = 0;
			PolygonClassification |= 4;
		}
	}

	if (PolygonClassification == 4)
		return _ConvexPolygon;
	else if (PolygonClassification == 1 || PolygonClassification == 2)
		return ClippedPoly;

    // Edges
	for (int i = 0; i < _ConvexPolygon.Length(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % _ConvexPolygon.Length();

		a = _ConvexPolygon[i0].m_Position;
		b = _ConvexPolygon[i1].m_Position;
		s = _ConvexPolygon[i0].m_TexCoord;
		t = _ConvexPolygon[i1].m_TexCoord;

		if (m_aClassification[i0] == 0 && m_aClassification[i1] == 0)
		{
			ClippedPoly.InsertLast(CVertex(a, s));
		}
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 - a.z) / ab.z;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == 0 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;
			fp32 w  = (1 + a.z) / -ab.z;

			ClippedPoly.InsertLast(CVertex(a, s));
			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (a.z - 1) / -ab.z;

			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 0)
		{
			vec3 ab = b - a;
			fp32 w  = (-a.z - 1) / ab.z;

			ClippedPoly.InsertLast(CVertex(a + w*b, s + w*(t-s)));
		}
		else if (m_aClassification[i0] == -1 && m_aClassification[i1] == 1)
		{
			vec3 ab = b - a;
			fp32 z  = 1.0 / ab.z;
			fp32 w0 = (-a.z - 1) * z;
			fp32 w1 = (1 - a.z) * z;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
		else if (m_aClassification[i0] == 1 && m_aClassification[i1] == -1)
		{
			vec3 ab = b - a;	
			fp32 z  = -1.0 / ab.z;
			fp32 w0 = (a.z - 1) * z;
			fp32 w1 = (1 + a.z) * z;
			vec2 st = t - s;

			ClippedPoly.InsertLast(CVertex(a + w0*ab, s + w0*st));
			ClippedPoly.InsertLast(CVertex(a + w1*ab, s + w1*st));
		}
	}

	return ClippedPoly;
}
*/
// ----------------------------------------------------------------
// Name:		ClipTriangle
// Description: None
// ----------------------------------------------------------------
bool CSWRenderer::ClipTriangle(CVertexList &rClippedPolygon,
							   const vec4 &c0, const vec4 &c1, const vec4 &c2,
							   const vec4 &h0, const vec4 &h1, const vec4 &h2,
							   const vec2 &uv0, const vec2 &uv1, const vec2 &uv2)
{
#ifdef ENABLE_CLIPPING
	if (c0.x < -c0.w || c0.x > c0.w ||
		c0.y < -c0.w || c0.y > c0.w ||
		c0.z < -c0.w || c0.z > c0.w)
		return false;

	if (c1.x < -c1.w || c1.x > c1.w ||
		c1.y < -c1.w || c1.y > c1.w ||
		c1.z < -c1.w || c1.z > c1.w)
		return false;

	if (c2.x < -c2.w || c2.x > c2.w ||
		c2.y < -c2.w || c2.y > c2.w ||
		c2.z < -c2.w || c2.z > c2.w)
		return false;

	/*
	CVertexList Poly;

	Poly.InsertLast(CVertex(h0, uv0));
	Poly.InsertLast(CVertex(h1, uv1));
	Poly.InsertLast(CVertex(h2, uv2));

	_rClippedPolygon = ClipZ(ClipY(ClipX(Poly)));
	*/
	rClippedPolygon.Clear();
	rClippedPolygon.InsertLast(CVertex(h0, uv0));
	rClippedPolygon.InsertLast(CVertex(h1, uv1));
	rClippedPolygon.InsertLast(CVertex(h2, uv2));
#else
	rClippedPolygon.Clear();
	rClippedPolygon.InsertLast(CVertex(h0, uv0));
	rClippedPolygon.InsertLast(CVertex(h1, uv1));
	rClippedPolygon.InsertLast(CVertex(h2, uv2));
#endif

	return true;
}

// ----------------------------------------------------------------
// Name:		ProjectTriangle
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::ProjectTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2)
{
	// World Space -> Homogenous Clip-Space
//	vec4 h0 = m_ProjectionMatrix * vec4(v0);
//	vec4 h1 = m_ProjectionMatrix * vec4(v1);
//	vec4 h2 = m_ProjectionMatrix * vec4(v2);
	vec4 h0 = vec4(v0) * m_ProjectionMatrix;
	vec4 h1 = vec4(v1) * m_ProjectionMatrix;
	vec4 h2 = vec4(v2) * m_ProjectionMatrix;

	if (h0.w <= 0 && h1.w <= 0 && h2.w <= 0)
		return;

	// Divide by w
	vec4 c0 = h0.HomogenousNormalized();
	vec4 c1 = h1.HomogenousNormalized();
	vec4 c2 = h2.HomogenousNormalized();

	// Backface culling
	fp32 EdgeX0 = c0.x - c1.x;
	fp32 EdgeY0 = c0.y - c1.y;
	fp32 EdgeX1 = c0.x - c2.x;
	fp32 EdgeY1 = c0.y - c2.y;

	if (EdgeX0 * EdgeY1 - EdgeY0 * EdgeX1 <= 0)
		return;

	// Clipping
	if (!ClipTriangle(m_ClippedPolygon, c0, c1, c2, h0, h1, h2, uv0, uv1, uv2))
		return;

	RasterizePolygon(m_ClippedPolygon);
}

// ----------------------------------------------------------------
// Name:		RasterizePolygon
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::RasterizePolygon(const CVertexList &ConvexPolygon)
{
	// Rasterize polygon
	for (int i = 1; i < m_ClippedPolygon.GetLength() - 1; i++)
	{
		vec4 h0  = m_ClippedPolygon[0	].m_Position;
		vec4 h1  = m_ClippedPolygon[i	].m_Position;
		vec4 h2  = m_ClippedPolygon[i + 1].m_Position;
		const vec2 &uv0 = m_ClippedPolygon[0	].m_TexCoord;
		const vec2 &uv1 = m_ClippedPolygon[i	].m_TexCoord;
		const vec2 &uv2 = m_ClippedPolygon[i + 1].m_TexCoord;

		// Z
		fp32 z0 = 1.0f / h0.w;
		fp32 z1 = 1.0f / h1.w;
		fp32 z2 = 1.0f / h2.w;

		h0.HomogenousNormalize();
		h1.HomogenousNormalize();
		h2.HomogenousNormalize();

		// Homogenous Clip-Space -> Screen Space
		vec3 s0,s1,s2;

		s0.x = (h0.x + 1.0f) * m_HalfViewport.x;
		s0.y = (1.0f - h0.y) * m_HalfViewport.y;
		s0.z = z0;
		s1.x = (h1.x + 1.0f) * m_HalfViewport.x;
		s1.y = (1.0f - h1.y) * m_HalfViewport.y;
		s1.z = z1;
		s2.x = (h2.x + 1.0f) * m_HalfViewport.x;
		s2.y = (1.0f - h2.y) * m_HalfViewport.y;
		s2.z = z2;

		// Texture Coordinates
		vec2 st0 = vec2(uv0.x * z0, uv0.y * z0);
		vec2 st1 = vec2(uv1.x * z1, uv1.y * z1);
		vec2 st2 = vec2(uv2.x * z2, uv2.y * z2);

		RasterizeTriangle(&s0, &s1, &s2, &st0, &st1, &st2);
	}
}

// ----------------------------------------------------------------
// Name:		RasterizeTriangle
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::RasterizeTriangle(vec3 *pVertex0, vec3 *pVertex1, vec3 *pVertex2, vec2 *pUV0, vec2 *pUV1, vec2 *pUV2)
{
	vec3 *pTopVertex	= pVertex0;
	vec3 *pMiddleVertex	= pVertex1;
	vec3 *pBottomVertex	= pVertex2;
	
	vec2 *pTopUV	= pUV0;
	vec2 *pMiddleUV	= pUV1;
	vec2 *pBottomUV	= pUV2;

	// Sort in increasing y order
	if (pTopVertex->y > pMiddleVertex->y)
	{
		Swap(pTopVertex, pMiddleVertex);
		Swap(pTopUV, pMiddleUV);
	}

	if (pTopVertex->y > pBottomVertex->y)
	{
		Swap(pTopVertex, pBottomVertex);
		Swap(pTopUV, pBottomUV);
	}

	if (pMiddleVertex->y > pBottomVertex->y)
	{
		Swap(pMiddleVertex, pBottomVertex);
		Swap(pMiddleUV, pBottomUV);
	}

	m_InvDeltaY20 = pBottomVertex->y - pTopVertex->y;

	if (m_InvDeltaY20 < Epsilon)
		return;

	m_InvDeltaY20 = 1.0f / m_InvDeltaY20;
	m_InvDeltaY21 = pBottomVertex->y - pMiddleVertex->y;
	m_InvDeltaY10 = pMiddleVertex->y - pTopVertex->y;

	fp32 EdgeX0 = pTopVertex->x - pBottomVertex->x;
	fp32 EdgeY0 = pTopVertex->y - pBottomVertex->y;
	fp32 EdgeX1 = pMiddleVertex->x - pTopVertex->x;
	fp32 EdgeY1 = pMiddleVertex->y - pTopVertex->y;

	if (EdgeX0 * EdgeY1 - EdgeY0 * EdgeX1 > 0)
		m_RightAligned = true;
	else
		m_RightAligned = false;


	fp32 *pZBuffer;
	fp32 DeltaY10 = m_InvDeltaY10; // Note, m_InvDeltaY10 is not yet inversed
	fp32 InvScanlineLength, InvZ;

	// Upper sub-triangle
	if (m_InvDeltaY10 > Epsilon)
	{
		m_InvDeltaY10 = 1.0f / m_InvDeltaY10;

		if (m_RightAligned)
		{
			m_XSlopeA					= (pBottomVertex->x - pTopVertex->x) * m_InvDeltaY20;
			m_XSlopeB					= (pMiddleVertex->x - pTopVertex->x) * m_InvDeltaY10;
			m_ZInterpolator.m_SlopeA	= (pBottomVertex->z - pTopVertex->z) * m_InvDeltaY20;
			m_ZInterpolator.m_SlopeB	= (pMiddleVertex->z - pTopVertex->z) * m_InvDeltaY10;
			m_Tex0Interpolator.m_SlopeA = (*pBottomUV - *pTopUV) * m_InvDeltaY20;
			m_Tex0Interpolator.m_SlopeB = (*pMiddleUV - *pTopUV) * m_InvDeltaY10;
		}
		else
		{
			m_XSlopeA					= (pMiddleVertex->x - pTopVertex->x) * m_InvDeltaY10;
			m_XSlopeB					= (pBottomVertex->x - pTopVertex->x) * m_InvDeltaY20;
			m_ZInterpolator.m_SlopeA	= (pMiddleVertex->z - pTopVertex->z) * m_InvDeltaY10;
			m_ZInterpolator.m_SlopeB	= (pBottomVertex->z - pTopVertex->z) * m_InvDeltaY20;
			m_Tex0Interpolator.m_SlopeA = (*pMiddleUV - *pTopUV) * m_InvDeltaY10;
			m_Tex0Interpolator.m_SlopeB = (*pBottomUV - *pTopUV) * m_InvDeltaY20;
		}

		m_MinY = pTopVertex->y;
		m_MaxY = pMiddleVertex->y;

		m_ScanlineStart = pTopVertex->x;
		m_ScanlineEnd = m_ScanlineStart + 1;
		m_ZInterpolator.m_A = m_ZInterpolator.m_B = pTopVertex->z;
		m_Tex0Interpolator.m_A = m_Tex0Interpolator.m_B = *pTopUV;

		// Rasterize all scanlines
		for (int y = m_MinY; y < m_MaxY; y++)
		{
			InvScanlineLength = 1.0f / (m_ScanlineEnd - m_ScanlineStart);

			m_ZInterpolator.m_C = m_ZInterpolator.m_A;
			m_ZInterpolator.CalcScanlineSlope(InvScanlineLength);
			m_Tex0Interpolator.m_C = m_Tex0Interpolator.m_A;
			m_Tex0Interpolator.CalcScanlineSlope(InvScanlineLength);

			pZBuffer = &m_pZBuffer[y][(int)m_ScanlineStart];

			for (int x = m_ScanlineStart; x < m_ScanlineEnd; x++)
			{
				InvZ = 1.0f / m_ZInterpolator.m_C;

				if (m_ZInterpolator.m_C > *pZBuffer)
				{
					putpixel(g_pScreenBuffer, x, y, m_pTexture0->ReadBox(vec2(m_Tex0Interpolator.m_C.x * InvZ, m_Tex0Interpolator.m_C.y * InvZ)));
					*pZBuffer = m_ZInterpolator.m_C;
				}

				m_ZInterpolator.AdvanceX();
				m_Tex0Interpolator.AdvanceX();
				pZBuffer++;
			}

			m_ScanlineStart += m_XSlopeA;
			m_ScanlineEnd += m_XSlopeB;

			m_ZInterpolator.AdvanceY();
			m_Tex0Interpolator.AdvanceY();
		}
	}

	// Lower sub-triangle
	if (m_InvDeltaY21 > Epsilon)
	{
		m_InvDeltaY21 = 1.0f / m_InvDeltaY21;

		if (m_RightAligned)
		{
			m_XSlopeA 					= (pBottomVertex->x - pTopVertex->x) * m_InvDeltaY20;
			m_XSlopeB 					= (pBottomVertex->x - pMiddleVertex->x) * m_InvDeltaY21;
			m_ZInterpolator.m_SlopeA	= (pBottomVertex->z - pTopVertex->z) * m_InvDeltaY20;
			m_ZInterpolator.m_SlopeB	= (pBottomVertex->z - pMiddleVertex->z) * m_InvDeltaY21;
			m_Tex0Interpolator.m_SlopeA = (*pBottomUV - *pTopUV) * m_InvDeltaY20;
			m_Tex0Interpolator.m_SlopeB = (*pBottomUV - *pMiddleUV) * m_InvDeltaY21;

			m_ScanlineStart				= pTopVertex->x + m_XSlopeA * DeltaY10;
			m_ScanlineEnd				= pMiddleVertex->x + 1;
			m_ZInterpolator.m_A			= pTopVertex->z + m_ZInterpolator.m_SlopeA * DeltaY10;
			m_ZInterpolator.m_B			= pMiddleVertex->z;
			m_Tex0Interpolator.m_A		= *pTopUV + m_Tex0Interpolator.m_SlopeA * DeltaY10;
			m_Tex0Interpolator.m_B		= *pMiddleUV;
		}
		else
		{
			m_XSlopeA 					= (pBottomVertex->x - pMiddleVertex->x) * m_InvDeltaY21;
			m_XSlopeB 					= (pBottomVertex->x - pTopVertex->x) * m_InvDeltaY20;
			m_ZInterpolator.m_SlopeA	= (pBottomVertex->z - pMiddleVertex->z) * m_InvDeltaY21;
			m_ZInterpolator.m_SlopeB	= (pBottomVertex->z - pTopVertex->z) * m_InvDeltaY20;
			m_Tex0Interpolator.m_SlopeA = (*pBottomUV - *pMiddleUV) * m_InvDeltaY21;
			m_Tex0Interpolator.m_SlopeB = (*pBottomUV - *pTopUV) * m_InvDeltaY20;

			m_ScanlineStart				= pMiddleVertex->x;
			m_ScanlineEnd				= pTopVertex->x + m_XSlopeB * DeltaY10 + 1;
			m_ZInterpolator.m_A 		= pMiddleVertex->z;
			m_ZInterpolator.m_B 		= pTopVertex->z + m_ZInterpolator.m_SlopeB * DeltaY10;
			m_Tex0Interpolator.m_A 		= *pMiddleUV;
			m_Tex0Interpolator.m_B 		= *pTopUV + m_Tex0Interpolator.m_SlopeB * DeltaY10;
		}

		m_MinY = pMiddleVertex->y;
		m_MaxY = pBottomVertex->y;

		// Rasterize all scanlines
		for (int y = m_MinY; y < m_MaxY; y++)
		{
			InvScanlineLength = 1.0f / (m_ScanlineEnd - m_ScanlineStart);

			m_ZInterpolator.m_C = m_ZInterpolator.m_A;
			m_ZInterpolator.CalcScanlineSlope(InvScanlineLength);
			m_Tex0Interpolator.m_C = m_Tex0Interpolator.m_A;
			m_Tex0Interpolator.CalcScanlineSlope(InvScanlineLength);

			pZBuffer = &m_pZBuffer[y][(int)m_ScanlineStart];

			for (int x = m_ScanlineStart; x < m_ScanlineEnd; x++)
			{
				InvZ = 1.0f / m_ZInterpolator.m_C;

				// Z Buffer
				if (m_ZInterpolator.m_C > *pZBuffer)
				{
					putpixel(g_pScreenBuffer, x, y, m_pTexture0->ReadBox(vec2(m_Tex0Interpolator.m_C.x * InvZ, m_Tex0Interpolator.m_C.y * InvZ)));
					*pZBuffer = m_ZInterpolator.m_C;
				}

				m_ZInterpolator.AdvanceX();
				m_Tex0Interpolator.AdvanceX();
				pZBuffer++;
			}

			m_ScanlineStart += m_XSlopeA;
			m_ScanlineEnd += m_XSlopeB;

			m_ZInterpolator.AdvanceY();
			m_Tex0Interpolator.AdvanceY();
		}
	}
}

/*
// ----------------------------------------------------------------
// Name:		RasterizeTriangle
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::RasterizeTriangle(vec3 *_pVertex0, vec3 *_pVertex1, vec3 *_pVertex2, vec3 *_pUV0, vec3 *_pUV1, vec3 *_pUV2)
{
	vec3 *pTopVertex	= _pVertex0;
	vec3 *pMiddleVertex	= _pVertex1;
	vec3 *pBottomVertex	= _pVertex2;
	
	vec3 *pTopUV	= _pUV0;
	vec3 *pMiddleUV	= _pUV1;
	vec3 *pBottomUV	= _pUV2;

	// Sort in increasing y order
	if (pTopVertex->y > pMiddleVertex->y)
	{
		Swap(pTopVertex, pMiddleVertex);
		Swap(pTopUV, pMiddleUV);
	}

	if (pTopVertex->y > pBottomVertex->y)
	{
		Swap(pTopVertex, pBottomVertex);
		Swap(pTopUV, pBottomUV);
	}

	if (pMiddleVertex->y > pBottomVertex->y)
	{
		Swap(pMiddleVertex, pBottomVertex);
		Swap(pMiddleUV, pBottomUV);
	}


	fp32 dx1 = (pMiddleVertex->x - pTopVertex->x) / (pMiddleVertex->y - pTopVertex->y);
	fp32 dx2 = (pBottomVertex->x - pTopVertex->x) / (pBottomVertex->y - pTopVertex->y);
	fp32 x1 = pTopVertex->x;
	fp32 x2 = x1;

	m_Tex0Interpolator.m_SlopeA = (*pMiddleUV - *pTopUV) / (pMiddleVertex->y - pTopVertex->y);
	m_Tex0Interpolator.m_SlopeB = (*pBottomUV - *pTopUV) / (pBottomVertex->y - pTopVertex->y);
	m_Tex0Interpolator.m_A = m_Tex0Interpolator.m_B = *pTopUV;

	int y = pTopVertex->y;
	for (; y < (int)pMiddleVertex->y; y++)
	{
		fp32 InvScanlineLength = 1.0f / NMath::Abs(x2 - x1);

		m_Tex0Interpolator.m_C = m_Tex0Interpolator.m_A;
		m_Tex0Interpolator.CalcScanlineSlope(InvScanlineLength);

		for (int x = (int)Min(x1, x2); x < (int)Max(x1, x2); x++)
		{
			fp32 InvZ = 1.0f / m_Tex0Interpolator.m_C.z;

			putpixel(g_pScreenBuffer, x, y, m_pTexture0->ReadBox(vec2(m_Tex0Interpolator.m_C.x * InvZ, m_Tex0Interpolator.m_C.y * InvZ)));
			m_Tex0Interpolator.AdvanceX();
		}

		x1 += dx1;
		x2 += dx2;
		m_Tex0Interpolator.AdvanceY();
	}

	dx1 = (pBottomVertex->x - pMiddleVertex->x) / (pBottomVertex->y - pMiddleVertex->y);
	x1 = pMiddleVertex->x;

	m_Tex0Interpolator.m_SlopeA = (*pBottomUV - *pMiddleUV) / (pBottomVertex->y - pMiddleVertex->y);
	m_Tex0Interpolator.m_A = *pMiddleUV;

	for (; y < (int)pBottomVertex->y; y++)
	{
		fp32 InvScanlineLength = 1.0f / NMath::Abs(x2 - x1);

		m_Tex0Interpolator.m_C = m_Tex0Interpolator.m_A;
		m_Tex0Interpolator.CalcScanlineSlope(InvScanlineLength);

		for (int x = (int)Min(x1, x2); x < (int)Max(x1, x2); x++)
		{
			fp32 InvZ = 1.0f / m_Tex0Interpolator.m_C.z;

			putpixel(g_pScreenBuffer, x, y, m_pTexture0->ReadBox(vec2(m_Tex0Interpolator.m_C.x * InvZ, m_Tex0Interpolator.m_C.y * InvZ)));
			m_Tex0Interpolator.AdvanceX();
		}

		x1 += dx1;
		x2 += dx2;

		m_Tex0Interpolator.AdvanceY();
	}
}*/

#include <engine/visual/mesh.h>

CSWRenderer Renderer;

//
void RenderMesh(const NEngine::CMesh &Mesh)
{
	const NEngine::CMesh::CBatch &Batch = Mesh.GetBatch(0);
	const NEngine::CMesh::CAttribute *pTexCoords = Batch.GetTexCoordAttribute();

	for (int i = 0; i < Batch.GetPolygonCount(); i++)
	{
		const NEngine::CMesh::CPolygon &Poly = Batch.GetPolygon(i);

		int i0 = Poly.m_Indices[0];
		int i1 = Poly.m_Indices[1];
		int i2 = Poly.m_Indices[2];

		Renderer.DrawTriangle(	Batch.GetVertex(i0), Batch.GetVertex(i1), Batch.GetVertex(i2),
								pTexCoords->GetVector2(i0), pTexCoords->GetVector2(i1), pTexCoords->GetVector2(i2));
	}
}

//
int main()
{
	const int Width  = 1024;
	const int Height = 768;

	allegro_init();
	install_keyboard();
	set_color_depth(16);
	set_gfx_mode(GFX_AUTODETECT_WINDOWED, Width, Height, 0, 0);
//	g_pScreenBuffer = create_bitmap(Width,Height);

//	CTimer Timer;

	//
//	CTexture Tex, Tex2;

//	Renderer.Init();
//	Renderer.SetViewport(Width,Height);
//	Renderer.SetTexture0(&Tex);

//	Tex.Load("d:/code/projects/uncreation/textures/misc/floor.tga");
//	Tex.Load("hellknight.png");

	//
//	TVector<CString> Materials;
//	NEngine::CMesh Mesh;

//	Mesh.Load(NFoo::CFileReader("d:/code/projects/uncreation/data/jeep1.ms3d"), Materials);
//	Mesh.Load(NFoo::CFileReader("hellknight.md5mesh"), Materials);
//	Mesh.LoadAnimation(NFoo::CFileReader("idle2.md5anim"));
//	Mesh.Optimize();
//	Mesh.BuildOptimizedIndexList();

	fp32 FrameTime = 0;
	int FPS;

	while (!keypressed())
	{
		/*
		FPS = 1.0f / (Timer.GetElapsedSeconds_fp32() - FrameTime);
		FrameTime = Timer.GetElapsedSeconds_fp32();
		Mesh.Animate(FrameTime);

		Renderer.m_ModelViewMatrix.ConstructIdentity();
//		Renderer.m_ModelViewMatrix.RotateX(0.3f * FrameTime);
		Renderer.m_ModelViewMatrix.RotateY(0.4f * FrameTime);
//		Renderer.m_ModelViewMatrix.RotateZ(0.5f * FrameTime);
		Renderer.m_ModelViewMatrix.Translate(vec3(0,-10,-20));

		clear(g_pScreenBuffer);
		Renderer.ClearZBuffer();
		RenderMesh(Mesh);

		textprintf(g_pScreenBuffer, font, 2, 2, 0xFFFF, "FPS: %i", FPS);
		acquire_screen();
        blit(g_pScreenBuffer,screen,0,0,0,0,Width,Height);
		release_screen();
		*/
	}

	allegro_exit();

	return 0;
}
