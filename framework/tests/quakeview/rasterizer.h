#pragma once

#include <framework/base/cpu/v128.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>

enum
{
	RASTER_FACE_MAXVERTICES = 32
};

struct QFramebuffer
{
	QFramebuffer(int Width, int Height, uint32* pBuf) : m_Width(Width), m_Height(Height), m_pBuf(pBuf) { }

	int m_Width;
	int m_Height;
	uint32* m_pBuf;
};

class QRasterizer
{
public:
	QRasterizer(QFramebuffer Framebuffer);
	~QRasterizer();

	void SetModelViewMatrix(const mat4&);
	void SetProjectionMatrix(const mat4&);

	void RasterBegin();
	void RasterFace(vec3* pV, vec2* pUV, int nV);
	void RasterEnd();

private:
	void ScanTriangle(const vec4* pV0, const vec4* pV1, const vec4* pV2);
	void ScanTriangle2(const vec4* pV0, const vec4* pV1, const vec4* pV2);
	void ScanTriangle3(const vec4* pV0, const vec4* pV1, const vec4* pV2);
	void ClipFace(fp32 NearClip, vec4* pVIn, int nVIn, vec4* pVOut, int& nVOut);

private:
	QFramebuffer m_Framebuffer;

	v128 m_ViewportMul;
	v128 m_ViewportAdd;

	mat4 m_ProjMat;
	mat4 m_ModelViewMat;
};

