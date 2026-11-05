// ----------------------------------------------------------------
// File: renderutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/mat4.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/gpu/gpu_geometry.h>

class FBitmap;
class FGpuContext;
class FGpuFramebuffer;
class FGpuTexture;
class FGpuThread;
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

	// Transform for mapping [-1,1] to [0,1]. Useful in texture projection
	const mat4& GetTextureBiasTransform() const { return m_TextureBiasTransform; }
	// Transform for mapping [-1,1] to [0,1] with flipped y coordinate. Useful in texture projection
	const mat4& GetTextureBiasFlipYTransform() const { return m_TextureBiasFlipYTransform; }
	// Unit orthographic projection transform mapping [0,1] to clip space
	const mat4& GetUnitOrthoProjectionTransform() const { return m_UnitOrthoProjectionTransform; }
	// Geometry forming a quad from top left (0,0) to bottom right (1,1)
	FGpuGeometry* GetUnitQuadGeometry() { return m_UnitQuadGeometry.GetPtr(); }

	// Creates a cone around the Z axis
	static void CreateCone(FGpuContext*, float32 Height, float32 Radius, int nSegments, FGpuGeometry*);
	// Creates a geodesic sphere
	static void CreateSphere(FGpuContext*, float32 Radius, int nSubdivisions, FGpuGeometry*);
	// Creates a rectangle on the XZ plane
	static void CreateRectangle(FGpuContext*, float32 SizeX, float32 SizeZ, FGpuGeometry*);
	// Create billboard geometry
	static FGpuGeometry* CreateDynamicBillboard(FRenderContext*, const vec3& Position, float32 Size, int Flags = 0);
	// Read an SRGB8_A8 texture into a bitmap, stalls the GPU, KeepSize crops from the uv origin (0 keeps all) and pGpuThread is null without a GPU thread
	static bool ReadbackTextureBlocking(FGpuContext*, FGpuThread* pGpuThread, FGpuTexture*, FBitmap&, const ivec2& KeepSize = ivec2(0, 0));

private:
	mat4 m_TextureBiasTransform;
	mat4 m_TextureBiasFlipYTransform;
	mat4 m_UnitOrthoProjectionTransform;
	FUniquePtr<FGpuGeometry> m_UnitQuadGeometry;
};
