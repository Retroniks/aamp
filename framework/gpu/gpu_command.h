// ----------------------------------------------------------------
// File: gpu_command.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/util/color.h>
#include "gpu_types.h"

class FRenderTarget;
class FRenderAttrib;
class FRenderGeometry;

// ----------------------------------------------------------------
// Class:		FRenderCommand
// Description: N/A
// ----------------------------------------------------------------
class FRenderCommand
{
public:
	FRenderCommand() : m_Viewport(0), m_Priority(0) { }

	void SetPriority(int32 Priority) { m_Priority = Priority; }
	void SetAttrib(FRenderAttrib* pAttrib) { m_pAttrib = pAttrib; }

	// Attributes, can be null
	FRenderAttrib const* m_pAttrib;
	// Viewport <x,y,w,h> 15-bit each, 4-bits for flags
	union
	{
		uint64 m_Viewport;
		struct
		{
			uint32 m_ViewportX : 15;
			uint32 m_ViewportY : 15;
			uint32 m_ViewportW : 15;
			uint32 m_ViewportH : 15;
			uint32 m_ViewportOriginTopLeft : 1;
			uint32 m_ViewportUnsued : 3;
		};
	};
	// Priority
	int32 m_Priority;
	// Command id
	FRenderCommandType m_Type : 4;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Chain
// Description: N/A
// ----------------------------------------------------------------
class FRenderCommand_Chain : public FRenderCommand
{
public:
	FRenderCommand_Chain() { m_Type = F_RENDER_COMMAND_CHAIN; }

	void Add(FRenderCommand* pCmd)
	{
		F_ASSERT2(m_nCommands < m_nMaxCommands, "Command chain overrun");
		m_ppCommands[m_nCommands++] = pCmd;
	}

	// Pointer to command list
	FRenderCommand** m_ppCommands;
	// Maximum number of commands that can be hold
	uint16 m_nMaxCommands;
	// Current number of commands
	uint16 m_nCommands;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Clear
// Description: N/A
// ----------------------------------------------------------------
class FRenderCommand_Clear : public FRenderCommand
{
public:
	FRenderCommand_Clear() : m_ClearFlags(0) { m_Type = F_RENDER_COMMAND_CLEAR; }

	// Enable color-buffer clear
	void EnableColorClear(const FColor128f& ClearTo)
	{
		m_Color = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_COLOR;
	}

	// Enable depth-buffer clear
	void EnableDepthClear(fp32 ClearTo)
	{
		m_Depth = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_DEPTH;
	}

	// Enable stencil-buffer clear
	void EnableStencilClear(uint8 ClearTo)
	{
		m_Stencil = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_STENCIL;
	}

	// Clear color to clear to
	FColor128f m_Color;
	// Depth value to clear to
	fp32 m_Depth;
	// Stencil value to clear to
	uint8 m_Stencil;
	// What buffers to clear
	uint8 m_ClearFlags;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Target
// Description: N/A
// ----------------------------------------------------------------
class FRenderCommand_Target : public FRenderCommand
{
public:
	FRenderCommand_Target() : m_pTarget(nullptr), m_ColorAttachmentMipLevel(0) { m_Type = F_RENDER_COMMAND_TARGET; }

	// Set target to switch to
	void SetTarget(FRenderTarget* pTarget) { m_pTarget = pTarget; }

	// What render target to switch to
	FRenderTarget* m_pTarget;
	// What mipmap level to render to (default 0)
	uint16 m_ColorAttachmentMipLevel;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Geometry
// Description: N/A
// ----------------------------------------------------------------
class FRenderCommand_Geometry : public FRenderCommand
{
public:
	FRenderCommand_Geometry() : m_pGeometry(nullptr) { m_Type = F_RENDER_COMMAND_GEOMETRY; }

	// Set geometry
	void SetGeometry(const FRenderGeometry* pGeometry) { m_pGeometry = pGeometry; }
	// Set geometry
	void SetGeometry(const FRenderGeometry& rGeometry) { m_pGeometry = &rGeometry; }

	// Pointer to geometry
	FRenderGeometry const* m_pGeometry;
};

