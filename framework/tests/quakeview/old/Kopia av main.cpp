#include <allegro.h>
#include <foo/func/bitmap.h>
#include <foo/func/filestream.h>
#include <framework/math/math.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/math/vector4.h>
#include <framework/math/matrix4.h>
#include <framework/func/func.h>
#include <framework/func/timer.h>
#include <framework/func/string.h>
#include <framework/func/staticvector.h>

#include "texture.h"

using namespace NFramework;

//#define ENABLE_ZBUFFER
#define ENABLE_CLIPPING
//#define ENABLE_BILINEAR

BITMAP *g_pScreenBuffer;

const fp32 Epsilon = 0.00001f;

//
// CVertex
//
class CVertex
{
public:
	CVertex() { }
	CVertex(const vec3 &_Pos, const vec2 &_TexCoord) : m_Position(_Pos), m_TexCoord(_TexCoord) { }

	vec3						m_Position;
	vec2						m_TexCoord;
};

//
// CSWRenderer
//
class CSWRenderer
{
	typedef TVector<CVertex> CVertexList;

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

		inline void CalcScanlineSlope(fp32 _InvT)
		{
			m_ScanlineSlope = (m_B - m_A) * _InvT;
		}

		T	m_A, m_B, m_C;
		T	m_SlopeA, m_SlopeB;
		T	m_ScanlineSlope;
	};

public:
	bool				Init();

	void				SetViewport(int32, int32);
	void				SetPerspectiveProjection(fp32 _zNear, fp32 _zFar, fp32 _FOV);

	void				ClearZBuffer();
	void				DrawTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	void				LookAt(const vec3 &_Pos, const vec3 &_ViewPos, const vec3 &_Up);

	void				SetTexture0(CTexture *_pTexture) { m_pTexture0 = _pTexture; }

	mat4				m_ModelViewMatrix;

private:
	void				ProjectTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	void				RasterizeTriangle(vec3 *pPoint0, vec3 *pPoint1, vec3 *pPoint2, vec3 *pUV0, vec3 *pUV1, vec3 *pUV2);

    bool				ClipTriangle(CVertexList &, const vec4 &h0, const vec4 &h1, const vec4 &h2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2);
	CVertexList			ClipX(const CVertexList &_ConvexPolygon);
	CVertexList			ClipY(const CVertexList &_ConvexPolygon);
	CVertexList			ClipZ(const CVertexList &_ConvexPolygon);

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

	TInterpolator<vec3>	m_Tex0Interpolator;
	TInterpolator<fp32>	m_ZInterpolator;

	bool				m_RightAligned;
};

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CSWRenderer::Init()
{
	SetPerspectiveProjection(10, 1024, 90);

	m_ModelViewMatrix.ConstructIdentity();

	return true;
}

// ----------------------------------------------------------------
// Name:		SetViewport
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::SetViewport(int32 _Width, int32 _Height)
{
	m_Viewport.x = _Width;
	m_Viewport.y = _Height;
	m_HalfViewport.x = _Width * 0.5f;
	m_HalfViewport.y = _Height * 0.5f;

	// Allocate Z-Buffer
	m_pZBuffer = new fp32* [_Height];

	for (int i = 0; i < _Height; i++)
		m_pZBuffer[i] = new fp32 [_Width];
}

// ----------------------------------------------------------------
// Name:		SetPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void CSWRenderer::SetPerspectiveProjection(fp32 _zNear, fp32 _zFar, fp32 _FOV)
{
	fp32 FOV = _FOV * 0.5 * PI / 180;

	fp32 Aspect = 4.0f / 3.0f;
	fp32 f = 1.0f / NFoo::tan(FOV);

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
	m_ProjectionMatrix[2][2] = (_zFar + _zNear) / (_zNear - _zFar);
	m_ProjectionMatrix[3][2] = (2 * _zFar * _zNear) / (_zNear - _zFar);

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
TVector<CVertex> CSWRenderer::ClipConvexPolygon(const TVector<CVertex> &_ConvexPolygon, const vec3 &_PlaneOrigin, const vec3 &_PlaneNormal)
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
	ProjectTriangle(m_ModelViewMatrix * v0, m_ModelViewMatrix * v1, m_ModelViewMatrix * v2, uv0, uv1, uv2);
}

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

// ----------------------------------------------------------------
// Name:		ClipTriangle
// Description: None
// ----------------------------------------------------------------
bool CSWRenderer::ClipTriangle(CVertexList &_rClippedPolygon, const vec4 &h0, const vec4 &h1, const vec4 &h2, const vec2 &uv0, const vec2 &uv1, const vec2 &uv2)
{
#ifdef ENABLE_CLIPPING
	if (h0.x < -h0.w || h0.x > h0.w ||
		h0.y < -h0.w || h0.y > h0.w ||
		h0.z < -h0.w || h0.z > h0.w)
		return false;

	if (h1.x < -h1.w || h1.x > h1.w ||
		h1.y < -h1.w || h1.y > h1.w ||
		h1.z < -h1.w || h1.z > h1.w)
		return false;

	if (h2.x < -h2.w || h2.x > h2.w ||
		h2.y < -h2.w || h2.y > h2.w ||
		h2.z < -h2.w || h2.z > h2.w)
		return false;

	CVertexList Poly;

	Poly.InsertLast(CVertex(h0, uv0));
	Poly.InsertLast(CVertex(h1, uv1));
	Poly.InsertLast(CVertex(h2, uv2));

	_rClippedPolygon = ClipZ(ClipY(ClipX(Poly)));
#else
	_rClippedPolygon.Clear();
	_rClippedPolygon.InsertLast(CVertex(h0, uv0));
	_rClippedPolygon.InsertLast(CVertex(h1, uv1));
	_rClippedPolygon.InsertLast(CVertex(h2, uv2));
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
	vec4 h0 = m_ProjectionMatrix * vec4(v0);
	vec4 h1 = m_ProjectionMatrix * vec4(v1);
	vec4 h2 = m_ProjectionMatrix * vec4(v2);

	h0.HomogenousNormalize();
	h1.HomogenousNormalize();
	h2.HomogenousNormalize();

	// Backface culling
	fp32 EdgeX0 = h0.x - h1.x;
	fp32 EdgeY0 = h0.y - h1.y;
	fp32 EdgeX1 = h0.x - h2.x;
	fp32 EdgeY1 = h0.y - h2.y;

	if (EdgeX0 * EdgeY1 - EdgeY0 * EdgeX1 <= 0)
		return;

	// Clipping
	if (!ClipTriangle(m_ClippedPolygon, h0, h1, h2, uv0, uv1, uv2))
		return;

	// Rasterize polygon
	for (int i = 1; i < m_ClippedPolygon.Length() - 1; i++)
	{
		const vec3 &h0  = m_ClippedPolygon[0	].m_Position;
		const vec3 &h1  = m_ClippedPolygon[i	].m_Position;
		const vec3 &h2  = m_ClippedPolygon[i + 1].m_Position;
		const vec2 &uv0 = m_ClippedPolygon[0	].m_TexCoord;
		const vec2 &uv1 = m_ClippedPolygon[i	].m_TexCoord;
		const vec2 &uv2 = m_ClippedPolygon[i + 1].m_TexCoord;

		// Z
		fp32 z0 = 1.0f / h0.w;
		fp32 z1 = 1.0f / h1.w;
		fp32 z2 = 1.0f / h2.w;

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
		vec3 st0 = vec3(uv0.x * z0, uv0.y * z0, z0);
		vec3 st1 = vec3(uv1.x * z1, uv1.y * z1, z1);
		vec3 st2 = vec3(uv2.x * z2, uv2.y * z2, z2);

		RasterizeTriangle(&s0, &s1, &s2, &st0, &st1, &st2);
	}
}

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
				InvZ = 1.0f / m_Tex0Interpolator.m_C.z;

				if (m_ZInterpolator.m_C < *pZBuffer)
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
				InvZ = 1.0f / m_Tex0Interpolator.m_C.z;

				// Z Buffer
				if (m_ZInterpolator.m_C < *pZBuffer)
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
void RenderMesh(const NEngine::CMesh &_Mesh)
{
	const NEngine::CMesh::CBatch &Batch = _Mesh.Batch(0);
	const NEngine::CMesh::CAttribute *pTexCoords = Batch.TexCoordAttribute();

	for (int i = 0; i < Batch.PolygonCount(); i++)
	{
		const NEngine::CMesh::CPolygon &Poly = Batch.Polygon(i);

		int i0 = Poly.m_Indices[0];
		int i1 = Poly.m_Indices[1];
		int i2 = Poly.m_Indices[2];

		Renderer.DrawTriangle(	Batch.Vertex(i0), Batch.Vertex(i1), Batch.Vertex(i2),
								pTexCoords->GetVector2(i0), pTexCoords->GetVector2(i1), pTexCoords->GetVector2(i2));
	}
}

//
int32 FooMain(int8*)
{
	const int Width  = 640;
	const int Height = 480;

	allegro_init();
	install_keyboard();
	set_color_depth(16);
	set_gfx_mode(GFX_AUTODETECT_WINDOWED, Width, Height, 0, 0);
	g_pScreenBuffer = create_bitmap(Width,Height);

	CTimer Timer;

	//
	CTexture Tex, Tex2;

	Renderer.Init();
	Renderer.SetViewport(Width,Height);
	Renderer.SetTexture0(&Tex);

	Tex.Load("d:/code/projects/uncreation/textures/misc/floor.tga");
//	Tex.Load("hellknight.png");

	//
	TVector<CString> Materials;
	NEngine::CMesh Mesh;

	Mesh.Load(NFoo::CFileReader("d:/code/projects/uncreation/maps/lmaptest.ms3d"), Materials);
//	Mesh.Load(NFoo::CFileReader("hellknight.md5mesh"), Materials);
//	Mesh.LoadAnimation(NFoo::CFileReader("idle2.md5anim"));
	Mesh.Optimize(NEngine::CMesh::EOptimize_All);

	fp32 FrameTime = 0;
	int FPS;

	while (!keypressed())
	{
		FPS = 1.0f / (Timer.ElapsedSeconds_fp32() - FrameTime);
		FrameTime = Timer.ElapsedSeconds_fp32();
		Mesh.Animate(FrameTime);

		Renderer.m_ModelViewMatrix.ConstructIdentity();
//		Renderer.m_ModelViewMatrix.RotateX(0.3f * FrameTime);
		Renderer.m_ModelViewMatrix.RotateY(0.4f * FrameTime);
//		Renderer.m_ModelViewMatrix.RotateZ(0.5f * FrameTime);
		Renderer.m_ModelViewMatrix.Translate(vec3(0,-30,-150));

		clear(g_pScreenBuffer);
		Renderer.ClearZBuffer();
		RenderMesh(Mesh);

		textprintf(g_pScreenBuffer, font, 2, 2, 0xFFFF, "FPS: %i", FPS);
		acquire_screen();
        blit(g_pScreenBuffer,screen,0,0,0,0,Width,Height);
		release_screen();
	}

	return 0;
}
