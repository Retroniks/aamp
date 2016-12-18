// ----------------------------------------------------------------
// File: gpu_command.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/util/color.h>
#include "gpu_types.h"

class FGpuAttrib;
class FGpuGeometry;
class FGpuFramebuffer;

// Command types
enum FGpuCommandType
{
	F_GPU_COMMAND_CHAIN,			// Chain of commands
	F_GPU_COMMAND_CLEAR,			// Clear buffers
	F_GPU_COMMAND_SETFRAMEBUFFER,	// Set render target
	F_GPU_COMMAND_RENDER,			// Render geometry
	F_GPU_COMMAND_PAGEFLIP,			// Page flip
};

// ----------------------------------------------------------------
// Class:		FGpuCommand
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand
{
public:
	FGpuCommand() : m_pAttrib(nullptr), m_Viewport(0), m_Priority(0) { }

	void SetPriority(int32 Priority) { m_Priority = Priority; }
	void SetAttrib(FGpuAttrib* pAttrib) { m_pAttrib = pAttrib; }

	// Attributes, can be null
	FGpuAttrib const* m_pAttrib;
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
	FGpuCommandType m_Type : 4;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_Chain
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand_Chain : public FGpuCommand
{
public:
	FGpuCommand_Chain() { m_Type = F_GPU_COMMAND_CHAIN; }

	void Add(FGpuCommand* pCmd)
	{
		F_ASSERT_MSG(m_nCommands < m_nMaxCommands, "Command chain overrun");
		m_ppCommands[m_nCommands++] = pCmd;
	}

	// Pointer to command list
	FGpuCommand** m_ppCommands;
	// Maximum number of commands that can be hold
	uint16 m_nMaxCommands;
	// Current number of commands
	uint16 m_nCommands;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_Clear
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand_Clear : public FGpuCommand
{
public:
	FGpuCommand_Clear() : m_ClearFlags(0) { m_Type = F_GPU_COMMAND_CLEAR; }

	// Enable color-buffer clear
	void ClearColor(const FColor128f& ClearTo)
	{
		m_Color = ClearTo;
		m_ClearFlags |= F_GPU_CLEAR_COLOR;
	}

	// Enable depth-buffer clear
	void ClearDepth(fp32 ClearTo)
	{
		m_Depth = ClearTo;
		m_ClearFlags |= F_GPU_CLEAR_DEPTH;
	}

	// Enable stencil-buffer clear
	void ClearStencil(uint8 ClearTo)
	{
		m_Stencil = ClearTo;
		m_ClearFlags |= F_GPU_CLEAR_STENCIL;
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
// Class:		FGpuCommand_SetFramebuffer
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand_SetFramebuffer : public FGpuCommand
{
public:
	FGpuCommand_SetFramebuffer() : m_pFramebuffer(nullptr), m_ColorAttachmentMipLevel(0) { m_Type = F_GPU_COMMAND_SETFRAMEBUFFER; }

	// Set framebuffer to switch to
	void SetFramebuffer(const FGpuFramebuffer* pFramebuffer) { m_pFramebuffer = const_cast<FGpuFramebuffer*>(pFramebuffer); }

	// What render target to switch to
	FGpuFramebuffer* m_pFramebuffer;
	// What mipmap level to render to (default 0)
	uint16 m_ColorAttachmentMipLevel;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_Render
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand_Render : public FGpuCommand
{
public:
	FGpuCommand_Render() : m_pGeometry(nullptr) { m_Type = F_GPU_COMMAND_RENDER; }

	// Set geometry
	void SetGeometry(const FGpuGeometry* pGeometry) { m_pGeometry = pGeometry; }
	// Set geometry
	void SetGeometry(const FGpuGeometry& rGeometry) { m_pGeometry = &rGeometry; }

	// Pointer to geometry
	FGpuGeometry const* m_pGeometry;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_PageFlip
// Description: N/A
// ----------------------------------------------------------------
class FGpuCommand_PageFlip : public FGpuCommand
{
public:
	FGpuCommand_PageFlip() { m_Type = F_GPU_COMMAND_PAGEFLIP; }
};
