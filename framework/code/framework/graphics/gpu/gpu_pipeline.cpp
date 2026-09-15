// ----------------------------------------------------------------
// File: gpu_pipeline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/serialize.h>
#include "gpu_attribute.h"
#include "gpu_pipeline.h"
#include "gpu_pipeline_util.h"
#include "gpu_shader.h"

// ----------------------------------------------------------------
// Function:	FGpuPipelineDesc
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineDesc::FGpuPipelineDesc(const FGpuGraphicsAttrib& Attrib, const FGpuGeometry& Geometry, const int* pColorFormats, int nColorFormats, int DepthFormat)
	: m_Shader(Attrib.m_Shader)
	, m_StencilOpFront(uint32(Attrib.m_StencilOpFront))
	, m_StencilOpBack(uint32(Attrib.m_StencilOpBack))
	, m_StencilTestFront(uint32(Attrib.m_StencilTestFront))
	, m_StencilTestBack(uint32(Attrib.m_StencilTestBack))
	, m_ShaderCombination(uint8(Attrib.m_ShaderCombination))
	, m_BlendMode(uint8(Attrib.m_BlendMode))
	, m_ZTest(uint8(Attrib.m_ZTest))
	, m_FaceCull(uint8(Attrib.m_FaceCull))
	, m_RasterMode(uint8(Attrib.m_RasterMode))
	, m_StencilMask(uint8(Attrib.m_StencilMask))
	, m_DepthOffset(uint16(Attrib.m_DepthOffset))
	, m_bWriteZ(bool(Attrib.m_bWriteZ))
	, m_bWriteColor(bool(Attrib.m_bWriteColor))
	, m_bStencil(bool(Attrib.m_bStencil))
	, m_Primitive(Geometry.GetPrimitive())
	, m_Stride(Geometry.GetStride())
	, m_nColorAttachments(uint8(nColorFormats))
	, m_DepthFormat(DepthFormat)
{
	F_ASSERT(nColorFormats >= 0 && nColorFormats <= F_GPU_MAX_COLOR_ATTACHMENTS);
	for (int i = 0; i < F_GPU_MAX_COLOR_ATTACHMENTS; i++)
		m_aColorFormats[i] = (i < nColorFormats) ? pColorFormats[i] : 0;
	for (int i = 0; i < F_GPU_MAX_VERTEX_ATTRIBS; i++)
		m_VertexAttribs[i] = Geometry.GetVertexAttrib(i);
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	N/A
// ----------------------------------------------------------------
FReader& operator >> (FReader& rReader, FGpuPipelineDesc& Desc)
{
	// Attrib
	FStringHash::LHashType ShaderHash;
	rReader >> ShaderHash;
	Desc.m_Shader = FStringHash(ShaderHash);
	rReader >> Desc.m_StencilOpFront;
	rReader >> Desc.m_StencilOpBack;
	rReader >> Desc.m_StencilTestFront;
	rReader >> Desc.m_StencilTestBack;
	rReader >> Desc.m_ShaderCombination;
	rReader >> Desc.m_BlendMode;
	rReader >> Desc.m_ZTest;
	rReader >> Desc.m_FaceCull;
	rReader >> Desc.m_RasterMode;
	rReader >> Desc.m_StencilMask;
	rReader >> Desc.m_DepthOffset;
	rReader >> Desc.m_bWriteZ;
	rReader >> Desc.m_bWriteColor;
	rReader >> Desc.m_bStencil;

	// Geometry
	for (auto& VA : Desc.m_VertexAttribs)
	{
		uint8 nComponents;
		uint8 DataType;
		uint8 bNormalize;
		uint8 bDeclared;
		rReader >> VA.m_Offset >> nComponents >> DataType >> bNormalize >> bDeclared;
		VA.m_nComponents = nComponents;
		VA.m_DataType = DataType;
		VA.m_bNormalize = bNormalize;
		VA.m_bDeclared = bDeclared;
	}

	rReader >> Desc.m_Primitive;
	rReader >> Desc.m_Stride;

	// Target formats
	rReader >> Desc.m_nColorAttachments;
	rReader >> Desc.m_aColorFormats;
	rReader >> Desc.m_DepthFormat;

	return rReader;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rWriter, const FGpuPipelineDesc& Desc)
{
	// Attrib
	rWriter << Desc.m_Shader.GetHash();
	rWriter << Desc.m_StencilOpFront;
	rWriter << Desc.m_StencilOpBack;
	rWriter << Desc.m_StencilTestFront;
	rWriter << Desc.m_StencilTestBack;
	rWriter << Desc.m_ShaderCombination;
	rWriter << Desc.m_BlendMode;
	rWriter << Desc.m_ZTest;
	rWriter << Desc.m_FaceCull;
	rWriter << Desc.m_RasterMode;
	rWriter << Desc.m_StencilMask;
	rWriter << Desc.m_DepthOffset;
	rWriter << Desc.m_bWriteZ;
	rWriter << Desc.m_bWriteColor;
	rWriter << Desc.m_bStencil;

	// Geometry
	for (const auto& VA : Desc.m_VertexAttribs)
		rWriter << VA.m_Offset << uint8(VA.m_nComponents) << uint8(VA.m_DataType) << uint8(VA.m_bNormalize) << uint8(VA.m_bDeclared);

	rWriter << Desc.m_Primitive;
	rWriter << Desc.m_Stride;

	// Target formats
	rWriter << Desc.m_nColorAttachments;
	rWriter << Desc.m_aColorFormats;
	rWriter << Desc.m_DepthFormat;

	return rWriter;
}

// ----------------------------------------------------------------
// Function:	FGpuPipelineKey
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineKey::FGpuPipelineKey(const FGpuPipelineDesc& Desc)
{
	m_ShaderKey = FGpuShaderBinary::GetUniqueKey(Desc.m_Shader.GetHash(), Desc.m_ShaderCombination);
	m_StateKey = FGpuPipelineUtil::GetStateKey(Desc);
	m_FormatKey = FGpuPipelineUtil::GetFormatKey(Desc);
	m_StencilKey = FGpuPipelineUtil::GetStencilKey(Desc);
	m_GeometryHash = FGpuPipelineUtil::GetGeometryHash(Desc);
	m_DepthOffset = Desc.m_DepthOffset;
}
