// ----------------------------------------------------------------
// File: gpu_opengl_sampler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include "gpu_opengl_context.h"
#include "gpu_opengl_sampler.h"
#include "gpu_opengl_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuSampler_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_OpenGL::FGpuSampler_OpenGL(FGpuContext_OpenGL* pContext, const FGpuSamplerDesc& Desc) : m_pContext(pContext), m_Desc(Desc)
{
}

// ----------------------------------------------------------------
// Function:	~FGpuSampler_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_OpenGL::~FGpuSampler_OpenGL()
{
	if (m_hSamplerGL)
		glDeleteSamplers(1, &m_hSamplerGL);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuSampler_OpenGL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Realize
// Description:	Create GL sampler object and apply filter/wrap parameters (GL thread only)
// ----------------------------------------------------------------
void FGpuSampler_OpenGL::Realize()
{
	if (m_hSamplerGL)
		return;

	glGenSamplers(1, &m_hSamplerGL);

	// Apply wrap mode
	const GLint WrapMode = FGpuTranslation_OpenGL::ToTextureClamp(m_Desc.m_Wrap);
	glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_WRAP_R, WrapMode);
	glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_WRAP_S, WrapMode);
	glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_WRAP_T, WrapMode);

	// Apply LOD parameters
	glSamplerParameterf(m_hSamplerGL, GL_TEXTURE_MIN_LOD, m_Desc.m_MinLod);
	glSamplerParameterf(m_hSamplerGL, GL_TEXTURE_MAX_LOD, m_Desc.m_MaxLod);
	glSamplerParameterf(m_hSamplerGL, GL_TEXTURE_LOD_BIAS, m_Desc.m_MipLodBias);

	// Apply anisotropy
	if (m_Desc.m_MaxAnisotropy > 1.0f)
	{
		GLfloat MaxAnisotropy;
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &MaxAnisotropy);
		glSamplerParameterf(m_hSamplerGL, GL_TEXTURE_MAX_ANISOTROPY, FMin(m_Desc.m_MaxAnisotropy, MaxAnisotropy));
	}

	// Apply filter mode
	FGpuTextureFilter Filter = m_Desc.m_Filter;
	if (Filter == F_GPU_TEXTURE_FILTER_SHADOW)
	{
		// Shadow sampler: depth comparison mode with configurable compare function
		glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_COMPARE_FUNC, FGpuTranslation_OpenGL::ToStencilTest(m_Desc.m_CompareOp));
		Filter = m_pContext->GetCapabilities().m_bSupportsHardwarePCF ? F_GPU_TEXTURE_FILTER_BILINEAR : F_GPU_TEXTURE_FILTER_NEAREST;
	}

	switch (Filter)
	{
		case F_GPU_TEXTURE_FILTER_NEAREST:
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case F_GPU_TEXTURE_FILTER_NEAREST_MIPMAP:
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case F_GPU_TEXTURE_FILTER_BILINEAR:
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP:
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glSamplerParameteri(m_hSamplerGL, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		default:
			F_ASSERT(false);
			break;
	}
}
