// ----------------------------------------------------------------
// File: normalcubemap.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_NORMALIZATION_CUBE_MAP_
#define _FRAMEWORK_NORMALIZATION_CUBE_MAP_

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
