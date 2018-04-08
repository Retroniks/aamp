// ----------------------------------------------------------------
// File: commonprogramconstants.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/mat4.h>

// ----------------------------------------------------------------
// Struct:		FGpuProgramConstants_ConstantColor
// Description: N/A
// ----------------------------------------------------------------
struct FGpuProgramConstants_ConstantColor
{
	mat4 m_ProjMat;
	vec4 m_Color;
};
