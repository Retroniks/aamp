// ----------------------------------------------------------------
// File: renderutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/mat4.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/gpu/gpu_geometry.h>

class FGpuContext;
class FGpuFramebuffer;
class FRenderContext;

// ----------------------------------------------------------------
// Class:		FRenderUtil
// Description:	Helper class
// ----------------------------------------------------------------
class FRenderUtil
{
	struct LBillboardVertex
	{
		vec2 m_TexCoord;
		vec3 m_Position;
	};

public:
	enum LBillboardFlag
	{
		BILLBOARD_FLAG_PERSPECTIVE_SCALE = F_BIT(0), // Scale with perspective
	};

	FRenderUtil(FGpuContext* pGpuContext);
	~FRenderUtil();

	// Apply Gaussian blur on pFramebuffer using another temporary framebuffer
	void GaussianBlur(FRenderContext*, int iPass, FGpuFramebuffer* pFramebuffer, FGpuFramebuffer* pTempFramebuffer, int MipLevel = 0, int iTempMipmap = 0);

	// Matrix for transforming [-1,1] to [0,1]. Useful in texture projection
	const mat4& GetTextureBiasMat() const { return m_TextureBiasMat; }
	// Matrix for transforming [-1,1] to [0,1] with flipped y coordinate. Useful in texture projection
	const mat4& GetTextureBiasFlipYMat() const { return m_TextureBiasFlipYMat; }
	// Matrix for transforming [-1,1] to [0,1] with flipped y coordinate. Useful in texture projection
	const mat4& GetUnitOrthoProjectionMat() const { return m_UnitOrthoProjectionMat; }
	// Geometry forming a quad from top left (0,0) to bottom right (1,1)
	FGpuGeometry* GetUnitQuadGeometry() { return m_UnitQuadGeometry.GetPtr(); }

	// Creates a cone around the Z axis
	static void CreateCone(FGpuContext*, fp32 Height, fp32 Radius, int nSegments, FGpuGeometry*);
	// Creates a geodesic sphere
	static void CreateSphere(FGpuContext*, fp32 Radius, int nSubdivisions, FGpuGeometry*);
	// Creates a rectangle on the XZ plane
	static void CreateRectangle(FGpuContext*, fp32 SizeX, fp32 SizeZ, FGpuGeometry*);
	// Create billboard geometry
	static FGpuGeometry* CreateDynamicBillboard(FRenderContext*, const vec3& Position, fp32 Size, int Flags = 0);

private:
	mat4 m_TextureBiasMat;
	mat4 m_TextureBiasFlipYMat;
	mat4 m_UnitOrthoProjectionMat;
	FUniquePtr<FGpuGeometry> m_UnitQuadGeometry;
	FGpuContext* m_pContext;
};
