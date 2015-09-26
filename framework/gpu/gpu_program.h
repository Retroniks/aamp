// ----------------------------------------------------------------
// File: gpu_program.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"
#include "gpu_resource.h"

// ----------------------------------------------------------------
// Class:		FGpuProgram
// Description: N/A
// ----------------------------------------------------------------
class FGpuProgram
{
	struct LBlendFunction
	{
		FGpuBlendOperation m_Source;
		FGpuBlendOperation m_Destination;
	};

	struct LStencilFunction
	{
		FGpuStencilOperation m_Fail : 4;
		FGpuStencilOperation m_ZFail : 4;
		FGpuStencilOperation m_ZPass : 4;
	};

public:
	FGpuProgram() { }
	virtual ~FGpuProgram() { }

private:
	//LBlendFunction m_BlendFunction;
	//LStencilFunction m_StencilFunctionBack;
	//LStencilFunction m_StencilFunctionFront;

	//uint32 m_StencilMask;
};
