// ----------------------------------------------------------------
// File: gpu_opengl_texture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include "gpu_opengl_context.h"
#include "gpu_opengl_texture.h"

// ----------------------------------------------------------------
// Function:	GetTextureBindingParameter
// Description:	Return the OpenGL binding query for a texture target
// ----------------------------------------------------------------
static GLenum GetTextureBindingParameter(GLenum Target)
{
	switch (Target)
	{
		case GL_TEXTURE_2D:
			return GL_TEXTURE_BINDING_2D;
		case GL_TEXTURE_CUBE_MAP:
			return GL_TEXTURE_BINDING_CUBE_MAP;
		case GL_TEXTURE_2D_ARRAY:
			return GL_TEXTURE_BINDING_2D_ARRAY;
		case GL_TEXTURE_3D:
			return GL_TEXTURE_BINDING_3D;
		default:
			F_ASSERT(false);
			return 0;
	}
}

// ----------------------------------------------------------------
// Function:	GetBoundTexture
// Description:	Return the texture bound to Target on the active texture unit
// ----------------------------------------------------------------
static GLuint GetBoundTexture(GLenum Target)
{
	GLint hTexture = 0;
	glGetIntegerv(GetTextureBindingParameter(Target), &hTexture);

	return GLuint(hTexture);
}

// ----------------------------------------------------------------
// Function:	FGpuTexture_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_OpenGL::FGpuTexture_OpenGL(FGpuContext_OpenGL* pContext, const FGpuTextureDesc& Desc) : FGpuTexture(Desc), m_pContext(pContext)
{
	m_TargetGL = FGpuTranslation_OpenGL::ToTextureTarget(m_Type);

	const int Depth = m_Type == F_GPU_TEXTURE_3D ? int(m_Depth) : 1;
	const int nMipLevels = HasMipmaps() ? GetNumMipLevels(m_Width, m_Height, Depth) : 1;

	for (int i = 0; i < nMipLevels; i++)
	{
		if (Desc.m_aData[i] == nullptr)
			continue;

		const size_t nBytes = Desc.GetMipDataSize(i);

		if (Desc.m_bFreeData)
		{
			m_aInitialData[i] = const_cast<uint8*>(static_cast<const uint8*>(Desc.m_aData[i]));
		}
		else
		{
			m_aInitialData[i] = new uint8 [nBytes];
			FMemory::Copy(m_aInitialData[i], Desc.m_aData[i], nBytes);
		}
	}
}

// ----------------------------------------------------------------
// Function:	~FGpuTexture_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_OpenGL::~FGpuTexture_OpenGL()
{
	if (m_hTextureGL)
		glDeleteTextures(1, &m_hTextureGL);

	for (int i = 0; i < F_GPU_MAX_MIP_LEVELS; i++)
		delete[] m_aInitialData[i];
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTexture_OpenGL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Realize
// Description:	Create GL texture object and upload all mip levels (must be on GL thread)
// ----------------------------------------------------------------
void FGpuTexture_OpenGL::Realize()
{
	if (m_hTextureGL)
		return;

	const GLuint hPreviousTexture = GetBoundTexture(m_TargetGL);
	glGenTextures(1, &m_hTextureGL);
	glBindTexture(m_TargetGL, m_hTextureGL);

	const GLenum PixelTypeGL = GLenum(FGpuTranslation_OpenGL::ToTextureType(m_Format));
	const GLenum FormatGL = GLenum(FGpuTranslation_OpenGL::ToTextureBaseFormat(m_Format));
	const GLint InternalFormatGL = FGpuTranslation_OpenGL::ToTextureInternalFormat(m_Format);
	const int Depth = m_Type == F_GPU_TEXTURE_3D ? int(m_Depth) : 1;
	const int nMipLevels = HasMipmaps() ? GetNumMipLevels(m_Width, m_Height, Depth) : 1;

	if (m_Type == F_GPU_TEXTURE_CUBE)
	{
		// Cubemap
		for (int i = 0; i < nMipLevels; i++)
		{
			const int MipWidth = GetMipWidth(i);
			const int MipHeight = GetMipHeight(i);
			const int FaceBytes = MipWidth * MipHeight * GetFormatBytesPerPixel(m_Format);
			const uint8* pFaceData = m_aInitialData[i];

			for (int iFace = 0; iFace < F_GPU_CUBE_FACE_COUNT; iFace++)
			{
				const void* pData = pFaceData ? pFaceData + iFace * FaceBytes : nullptr;
				glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + iFace, i, InternalFormatGL, MipWidth, MipHeight, 0, FormatGL, PixelTypeGL, pData);
			}

			delete[] m_aInitialData[i];
			m_aInitialData[i] = nullptr;
		}
	}
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
	{
		// 2D texture array
		const int nLayers = int(m_Depth);
		for (int i = 0; i < nMipLevels; i++)
		{
			const int MipWidth = GetMipWidth(i);
			const int MipHeight = GetMipHeight(i);

			glTexImage3D(GL_TEXTURE_2D_ARRAY, i, InternalFormatGL, MipWidth, MipHeight, nLayers, 0, FormatGL, PixelTypeGL, m_aInitialData[i]);
			delete[] m_aInitialData[i];
			m_aInitialData[i] = nullptr;
		}
	}
	else if (m_Type == F_GPU_TEXTURE_3D)
	{
		// 3D texture
		for (int i = 0; i < nMipLevels; i++)
		{
			const int MipWidth = GetMipWidth(i);
			const int MipHeight = GetMipHeight(i);
			const int MipDepth = FMax(1, Depth >> i);

			glTexImage3D(GL_TEXTURE_3D, i, InternalFormatGL, MipWidth, MipHeight, MipDepth, 0, FormatGL, PixelTypeGL, m_aInitialData[i]);
			delete[] m_aInitialData[i];
			m_aInitialData[i] = nullptr;
		}
	}
	else
	{
		// 2D texture
		for (int i = 0; i < nMipLevels; i++)
		{
			const int MipWidth = GetMipWidth(i);
			const int MipHeight = GetMipHeight(i);

			glTexImage2D(GL_TEXTURE_2D, i, InternalFormatGL, MipWidth, MipHeight, 0, FormatGL, PixelTypeGL, m_aInitialData[i]);
			delete[] m_aInitialData[i];
			m_aInitialData[i] = nullptr;
		}
	}

	glTexParameteri(m_TargetGL, GL_TEXTURE_MAX_LEVEL, nMipLevels - 1);
	glBindTexture(m_TargetGL, hPreviousTexture);
}

// ----------------------------------------------------------------
// Function:	UpdateData
// Description:	Upload new data to a specific mip level of an existing GL texture (must be on GL thread)
// ----------------------------------------------------------------
void FGpuTexture_OpenGL::UpdateData(const void* pData, int MipLevel, int Layer)
{
	F_ASSERT(m_hTextureGL != 0);

	const int MipWidth = GetMipWidth(MipLevel);
	const int MipHeight = GetMipHeight(MipLevel);
	const GLenum PixelTypeGL = GLenum(FGpuTranslation_OpenGL::ToTextureType(m_Format));
	const GLenum FormatGL = GLenum(FGpuTranslation_OpenGL::ToTextureBaseFormat(m_Format));

	const GLuint hPreviousTexture = GetBoundTexture(m_TargetGL);
	glBindTexture(m_TargetGL, m_hTextureGL);

	if (m_Type == F_GPU_TEXTURE_CUBE)
	{
		// Update cubemap face
		glTexSubImage2D(GLenum(GL_TEXTURE_CUBE_MAP_POSITIVE_X + Layer), MipLevel, 0, 0, MipWidth, MipHeight, FormatGL, PixelTypeGL, pData);
	}
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
	{
		// Update 2D array layer
		glTexSubImage3D(GL_TEXTURE_2D_ARRAY, MipLevel, 0, 0, Layer, MipWidth, MipHeight, 1, FormatGL, PixelTypeGL, pData);
	}
	else if (m_Type == F_GPU_TEXTURE_3D)
	{
		// Update 3D texture slice
		glTexSubImage3D(GL_TEXTURE_3D, MipLevel, 0, 0, Layer, MipWidth, MipHeight, 1, FormatGL, PixelTypeGL, pData);
	}
	else
	{
		// Update 2D texture
		glTexSubImage2D(GL_TEXTURE_2D, MipLevel, 0, 0, MipWidth, MipHeight, FormatGL, PixelTypeGL, pData);
	}

	glBindTexture(m_TargetGL, hPreviousTexture);
}

// ----------------------------------------------------------------
// Function:	UpdateSubData
// Description:	Update a sub-region of a texture at the given mip level and layer (must be on GL thread)
// ----------------------------------------------------------------
void FGpuTexture_OpenGL::UpdateSubData(const void* pData, int x, int y, int Width, int Height, int MipLevel, int Layer)
{
	F_ASSERT(m_hTextureGL != 0);

	const GLenum PixelTypeGL = GLenum(FGpuTranslation_OpenGL::ToTextureType(m_Format));
	const GLenum FormatGL = GLenum(FGpuTranslation_OpenGL::ToTextureBaseFormat(m_Format));

	const GLuint hPreviousTexture = GetBoundTexture(m_TargetGL);
	glBindTexture(m_TargetGL, m_hTextureGL);

	if (m_Type == F_GPU_TEXTURE_CUBE)
	{
		glTexSubImage2D(GLenum(GL_TEXTURE_CUBE_MAP_POSITIVE_X + Layer), MipLevel, x, y, Width, Height, FormatGL, PixelTypeGL, pData);
	}
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
	{
		glTexSubImage3D(GL_TEXTURE_2D_ARRAY, MipLevel, x, y, Layer, Width, Height, 1, FormatGL, PixelTypeGL, pData);
	}
	else if (m_Type == F_GPU_TEXTURE_3D)
	{
		glTexSubImage3D(GL_TEXTURE_3D, MipLevel, x, y, Layer, Width, Height, 1, FormatGL, PixelTypeGL, pData);
	}
	else
	{
		glTexSubImage2D(GL_TEXTURE_2D, MipLevel, x, y, Width, Height, FormatGL, PixelTypeGL, pData);
	}

	glBindTexture(m_TargetGL, hPreviousTexture);
}

// ----------------------------------------------------------------
// Function:	ReadData
// Description:	Reads with glGetTexImage for OpenGL before 4.5, which cannot read one layer of an array or 3D texture
// ----------------------------------------------------------------
bool FGpuTexture_OpenGL::ReadData(void* pData, int MipLevel, int Layer) const
{
	F_ASSERT(m_hTextureGL != 0);
	F_ASSERT(m_Type == F_GPU_TEXTURE_CUBE ? Layer >= 0 && Layer < F_GPU_CUBE_FACE_COUNT : Layer == 0);

	if (m_Type == F_GPU_TEXTURE_2D_ARRAY || m_Type == F_GPU_TEXTURE_3D)
		return false;

	const GLenum PixelTypeGL = GLenum(FGpuTranslation_OpenGL::ToTextureType(m_Format));
	const GLenum FormatGL = GLenum(FGpuTranslation_OpenGL::ToTextureBaseFormat(m_Format));

	const GLuint hPreviousTexture = GetBoundTexture(m_TargetGL);
	glBindTexture(m_TargetGL, m_hTextureGL);

	const GLenum ImageTargetGL = m_Type == F_GPU_TEXTURE_CUBE ? GLenum(GL_TEXTURE_CUBE_MAP_POSITIVE_X + Layer) : GLenum(GL_TEXTURE_2D);
	glGetTexImage(ImageTargetGL, MipLevel, FormatGL, PixelTypeGL, pData);

	glBindTexture(m_TargetGL, hPreviousTexture);

	return true;
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_OpenGL* FGpuTexture_OpenGL::Get(FGpuTexture* pTexture)
{
	return static_cast<FGpuTexture_OpenGL*>(ResolveTexture(pTexture));
}
