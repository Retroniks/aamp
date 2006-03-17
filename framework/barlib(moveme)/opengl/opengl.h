// ----------------------------------------------------------------
// File: opengl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FOO2_OPENGL
#define FOO2_OPENGL

#include <foo/base/base.h>

// Init
bool	Initialize(int Width, int Height, int ColorBits, int DepthBits, int StencilBits);
bool	Finalize();

// Handy Functions
void	QuickDrawTri();
void	QuickDrawQuad();
void	QuickDrawLine();

#endif
