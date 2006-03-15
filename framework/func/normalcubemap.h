// ----------------------------------------------------------------
// File: normalcubemap.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_NORMALIZATION_CUBE_MAP
#define FRAMEWORK_NORMALIZATION_CUBE_MAP

#include <framework/opengl/texture.h>

namespace NFramework
{

	//
	// Normalization Cube Map Texture
	//
	class CNormalCubeMap : private CTexture
	{
	public:
		void	Create(uint32);
		void	Bind() const { CTexture::Bind(); }
	};

}

#endif
