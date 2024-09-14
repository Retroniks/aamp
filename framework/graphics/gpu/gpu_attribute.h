// ----------------------------------------------------------------
// File: gpu_attribute.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/hash/stringhash.h>
#include "gpu_types.h"

class FGpuBuffer;
class FGpuTexture;

// ----------------------------------------------------------------
// Class:		FGpuAttrib
// Description: Render attribute state. Need shrinkage
// ----------------------------------------------------------------
class FGpuAttrib
{
public:
	FGpuAttrib();
	~FGpuAttrib();

	// Clear all texture slots
	void ClearTextures();
	// Disables clip rectangle test
	void ClearClipRect();

	// Set default values
	void SetDefault();
	// Set program
	void SetProgram(const FStringHash& Name, uint32 Combination = 0);
	// Set program constants
	void SetProgramConstants(int iBinding, FGpuBuffer*);
	// Set texture
	void SetTexture(int iBinding, const FGpuTexture*);
	// Sets depth-test mode
	void SetZTest(FGpuTest ZTest) { m_ZTest = ZTest; }
	// Sets face culling mode
	void SetFaceCull(FGpuCullMode FaceCull) { m_FaceCull = FaceCull; }
	// Sets blend mode
	void SetBlendMode(FGpuBlendMode BlendMode) { m_BlendMode = BlendMode;}
	// Sets raster mode
	void SetRasterMode(FGpuRasterMode RasterMode) { m_RasterMode = RasterMode;}
	// Sets depth offset values (0 - 255)
	void SetDepthOffset(int Factor, int Units) { m_DepthOffset = (Factor << 8) | Units; }
	// Enables or disables writes to the depth buffer
	void SetZWrite(bool bWriteZ) { m_bWriteZ = bWriteZ; }
	// Enables or disables writes to the color buffer
	void SetColorWrite(bool bWriteColor) { m_bWriteColor = bWriteColor; }
	// Enables or disables the stencil buffer
	void SetStencil(bool bStencil) { m_bStencil = bStencil; }
	// Sets stencil mask to	enable and disable writing of individual bits
	void SetStencilMask(uint8 Mask) { m_StencilMask = Mask; }
	// Sets stencil test mode for both back and front faces
	void SetStencilTest(FGpuTest Test, int Ref, int Mask);
	// Sets stencil test mode for back faces
	void SetStencilTestBack(FGpuTest Test, int Ref, int Mask);
	// Sets stencil test mode for front faces
	void SetStencilTestFront(FGpuTest Test, int Ref, int Mask);
	// Sets stencil operation for both back and front faces
	void SetStencilOp(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass);
	// Sets stencil operator for back faces
	void SetStencilOpBack(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass);
	// Sets stencil operator for front faces
	void SetStencilOpFront(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass);
	// Set scissor rectangle
	void SetScissorRect(const ivec2& Min, const ivec2& Max);
	// Set bit mask to enable/disable certain vertex attribute. Default is all bit set
	void SetVertexAttribUsageMask(uint32 Mask) { m_VertexAttribUsageMask = Mask; }
	// Enable flag
	void Enable(FGpuAttributeFlag Flag) { m_Flags |= Flag; }
	// Disable flag
	void Disable(FGpuAttributeFlag Flag) { m_Flags &= ~Flag; }

public:
	FGpuBuffer* m_pProgramConstants[F_GPU_MAX_CONSTANTBINDINGS];
	FGpuTexture* m_pTextures[F_GPU_MAX_TEXTUREBINDINGS];
	FStringHash m_Program;
	uint64 m_ScissorRect			: 48;
	uint32 m_ProgramCombination		: 32;
	uint32 m_StencilTestBack		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilTestFront		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilOpBack			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_StencilOpFront			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_DepthOffset			: 16;			// Units | (Factor<<8)
	uint32 m_StencilMask			: 8;
	uint32 m_VertexAttribUsageMask	: 8;
	uint32 m_Flags					: 8;
	uint32 m_BlendMode				: 4;
	uint32 m_ZTest					: 3;
	uint32 m_FaceCull				: 2;
	uint32 m_RasterMode				: 2;
	uint32 m_bWriteZ				: 1;
	uint32 m_bWriteColor			: 1;
	uint32 m_bStencil				: 1;
};
