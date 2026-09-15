// ----------------------------------------------------------------
// File: gpu_attribute.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/hash/stringhash.h>
#include "gpu_types.h"

class FGpuTexture;
class FGpuSampler;
class FGpuBuffer;

// ----------------------------------------------------------------
// Class:		FGpuBaseAttrib
// Description:	Shader resource attribute state shared by graphics and compute
// ----------------------------------------------------------------
class FGpuBaseAttrib
{
public:
	FGpuBaseAttrib() { SetDefault(); }
	~FGpuBaseAttrib() = default;

	// Clear all texture slots
	void ClearTextures();
	// Set default values
	void SetDefault();
	// Set shader
	void SetShader(const FStringHash& Name, uint32 Combination = 0);
	// Set shader constants
	void SetShaderConstants(int iBinding, const void* pData, uint32 Size);
	// Set texture and sampler at specified binding slot
	void SetTexture(int iBinding, const FGpuTexture*, const FGpuSampler*);
	// Set texture with a builtin sampler at specified binding slot
	void SetTexture(int iBinding, const FGpuTexture*, FGpuBuiltinSampler Sampler);
	// Set read-only storage buffer at specified binding slot
	void SetStorageBuffer(int iBinding, FGpuBuffer* pBuffer);

	// Returns true if the sampler pointer is a builtin sampler index
	static bool IsBuiltinSamplerEnum(const FGpuSampler* p) { return uintptr(p) & 1; }
	// Extracts the builtin sampler enum from a sentinel pointer
	static FGpuBuiltinSampler GetBuiltinSamplerEnum(const FGpuSampler* p) { return FGpuBuiltinSampler(uintptr(p) >> 1); }

public:
	FGpuShaderConstants m_ShaderConstants[F_GPU_MAX_CONSTANT_BINDINGS];
	FGpuTexture* m_pTextures[F_GPU_MAX_TEXTURE_BINDINGS];
	FGpuSampler* m_pSamplers[F_GPU_MAX_TEXTURE_BINDINGS];
	FGpuBuffer* m_pStorageBuffers[F_GPU_MAX_STORAGE_BINDINGS];
	FStringHash m_Shader;
	uint8 m_ShaderCombination;
};

// ----------------------------------------------------------------
// Class:		FGpuGraphicsAttrib
// Description:	Graphics render attribute state
// ----------------------------------------------------------------
class FGpuGraphicsAttrib : public FGpuBaseAttrib
{
public:
	FGpuGraphicsAttrib() { SetDefault(); }
	~FGpuGraphicsAttrib() = default;

	// Disables clip rectangle test
	void ClearScissorRect();
	// Set default values
	void SetDefault();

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
	uint64 m_ScissorRect			: 56;			// 14 bits per component
	uint64 m_StencilTestBack		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint64 m_StencilTestFront		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint64 m_StencilOpBack			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint64 m_StencilOpFront			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint64 m_DepthOffset			: 16;			// Units | (Factor<<8)
	uint64 m_StencilMask			: 8;
	uint64 m_VertexAttribUsageMask	: 8;
	uint64 m_Flags					: 8;
	uint64 m_BlendMode				: 4;
	uint64 m_ZTest					: 3;
	uint64 m_FaceCull				: 2;
	uint64 m_RasterMode				: 2;
	uint64 m_bWriteZ				: 1;
	uint64 m_bWriteColor			: 1;
	uint64 m_bStencil				: 1;
};

// ----------------------------------------------------------------
// Class:		FGpuComputeAttrib
// Description:	Compute shader resource attribute state
// ----------------------------------------------------------------
class FGpuComputeAttrib : public FGpuBaseAttrib
{
public:
	FGpuComputeAttrib() { SetDefault(); }
	~FGpuComputeAttrib() = default;

	// Set default values
	void SetDefault();
	// Set read-write storage buffer at specified binding slot
	void SetStorageBufferRW(int iBinding, FGpuBuffer* pBuffer);
	// Set read-write 2D storage texture and mip level at specified binding slot
	void SetStorageTextureRW(int iBinding, FGpuTexture* pTexture, int MipLevel = 0);

public:
	FGpuBuffer* m_pStorageBuffersRW[F_GPU_MAX_STORAGE_BINDINGS];
	FGpuTexture* m_pStorageTexturesRW[F_GPU_MAX_TEXTURE_BINDINGS];
	uint8 m_aStorageTextureRWMipLevels[F_GPU_MAX_TEXTURE_BINDINGS];
};
