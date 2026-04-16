// ----------------------------------------------------------------
// File: commonshaderconstants.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/mat4.h>

// ----------------------------------------------------------------
// Struct:		FGpuShaderConstants_ConstantColor
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuShaderConstants_ConstantColor
{
	mat4 m_ProjMat;
	vec4 m_Color;
};
