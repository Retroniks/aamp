// ----------------------------------------------------------------
// File: gpu_command.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/color.h>
#include "gpu_types.h"

class FGpuGraphicsAttrib;
class FGpuComputeAttrib;
class FGpuBuffer;
class FGpuGeometry;
class FGpuFramebuffer;
class FGpuTexture;
class FGpuTransferBuffer;

// Command types
enum FGpuCommandType : uint8
{
	F_GPU_COMMAND_CHAIN,					// Unsorted command chain

	F_GPU_COMMAND_BEGIN_RENDER,				// Begin render to a framebuffer or the swapchain
	F_GPU_COMMAND_RENDER_GEOMETRY,			// Render geometry
	F_GPU_COMMAND_END_RENDER,				// End render

	F_GPU_COMMAND_COPY_BUFFER,				// Copy between a transfer buffer and a GPU buffer
	F_GPU_COMMAND_COPY_TEXTURE_TO_BUFFER,	// Copy pixel data from a GPU texture to a transfer buffer

	F_GPU_COMMAND_DISPATCH_COMPUTE,			// Dispatch compute shader

	F_GPU_COMMAND_END_FRAME,				// End of frame
};

// ----------------------------------------------------------------
// Class:		FGpuCommand
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand
{
public:
	FGpuCommand() : m_pGraphicsAttrib(nullptr), m_Viewport(0), m_Priority(0) { }

	// Set command priority where lower means earlier execution
	void SetPriority(int32 Priority) { m_Priority = Priority; }
	// Set attributes
	void SetGraphicsAttrib(const FGpuGraphicsAttrib* pAttrib) { m_pGraphicsAttrib = pAttrib; }
	// Set the viewport
	void SetViewport(uint16 X, uint16 Y, uint16 W, uint16 H) { m_ViewportX = X; m_ViewportY = Y; m_ViewportW = W; m_ViewportH = H; }
	// Clear viewport
	void ClearViewport() { m_Viewport = 0; }

	// Attributes, can be null
	const FGpuGraphicsAttrib* m_pGraphicsAttrib;
	// Packed viewport
	union
	{
		uint64 m_Viewport;
		struct
		{
			uint16 m_ViewportX;
			uint16 m_ViewportY;
			uint16 m_ViewportW;
			uint16 m_ViewportH;
		};
	};
	// Priority
	int32 m_Priority;
	// Command type
	FGpuCommandType m_Type;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_Chain
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_Chain : public FGpuCommand
{
public:
	FGpuCommand_Chain() { m_Type = F_GPU_COMMAND_CHAIN; }

	void Add(const FGpuCommand* pCmd)
	{
		F_ASSERT_MSG(m_nCommands < m_nMaxCommands, "Command chain overrun");
		m_ppCommands[m_nCommands++] = pCmd;
	}

	// Pointer to command list
	FGpuCommand const** m_ppCommands;
	// Maximum number of commands that can be hold
	uint16 m_nMaxCommands;
	// Current number of commands
	uint16 m_nCommands;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_BeginRender
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_BeginRender : public FGpuCommand
{
public:
	FGpuCommand_BeginRender() { m_Type = F_GPU_COMMAND_BEGIN_RENDER; }

	// Set framebuffer to switch to
	void SetFramebuffer(const FGpuFramebuffer* pFramebuffer)
	{
		m_pFramebuffer = const_cast<FGpuFramebuffer*>(pFramebuffer);
	}

	// Enable color-buffer clear
	void ClearColor(const FColor128Linear& ClearTo)
	{
		m_Color = ClearTo;
		m_ClearFlags |= F_GPU_CLEAR_COLOR;
	}

	// Enable depth-buffer clear
	void ClearDepth(float32 ClearTo)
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

	// Memory barrier flags
	uint32 m_BarrierFlags = F_GPU_BARRIER_NONE;
	// Clear color to clear to
	FColor128Linear m_Color;
	// Depth value to clear to
	float32 m_Depth = 0.0f;
	// Stencil value to clear to
	uint8 m_Stencil = 0;
	// What buffers to clear
	uint8 m_ClearFlags = 0;

	// Framebuffer to switch to, nullptr renders to the swapchain
	FGpuFramebuffer* m_pFramebuffer = nullptr;
	// Swapchain settings to apply before acquire if rendering to swapchain, nullptr keeps the current
	const FGpuSwapchainDesc* m_pSwapchainDesc = nullptr;
	// What mipmap level to render to (default 0)
	uint8 m_ColorAttachmentMipLevel = 0;
	// What layer to render to, cubemap face or 3D depth slice
	uint8 m_ColorAttachmentLayer = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_Geometry
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_Geometry : public FGpuCommand
{
public:
	FGpuCommand_Geometry() { m_Type = F_GPU_COMMAND_RENDER_GEOMETRY; }

	// Set geometry
	void SetGeometry(const FGpuGeometry* pGeometry) { m_pGeometry = pGeometry; }
	// Set geometry
	void SetGeometry(const FGpuGeometry& rGeometry) { m_pGeometry = &rGeometry; }

	// Pointer to geometry
	FGpuGeometry const* m_pGeometry = nullptr;
	// If non-null, draw arguments are read from this buffer instead of geometry
	FGpuBuffer* m_pIndirectBuffer = nullptr;
	// Byte offset into the indirect buffer
	size_t m_IndirectOffset = 0;
	// Pre-draw memory barrier flags
	uint32 m_BarrierFlags = F_GPU_BARRIER_NONE;
	// Number of draw calls to issue (multi-draw indirect when > 1)
	uint32 m_nDrawCount = 1;
	// Number of instances to draw (1 = no instancing)
	uint32 m_nInstances = 1;
	// Index of the first instance
	uint32 m_iFirstInstance = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_EndRender
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_EndRender : public FGpuCommand
{
public:
	FGpuCommand_EndRender() { m_Type = F_GPU_COMMAND_END_RENDER; }
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_EndFrame
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_EndFrame : public FGpuCommand
{
public:
	FGpuCommand_EndFrame() { m_Type = F_GPU_COMMAND_END_FRAME; }
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_CopyBuffer
// Description:	Copies data between a transfer buffer and a GPU buffer
//				The direction is determined by the transfer buffers usage
// ----------------------------------------------------------------
class FGpuCommand_CopyBuffer : public FGpuCommand
{
public:
	FGpuCommand_CopyBuffer() { m_Type = F_GPU_COMMAND_COPY_BUFFER; }

	// Source (UPLOAD) or destination (DOWNLOAD)
	FGpuTransferBuffer* m_pTransferBuffer = nullptr;
	// Destination (UPLOAD) or source (DOWNLOAD)
	FGpuBuffer* m_pGpuBuffer = nullptr;
	// Byte offset into transfer buffer
	size_t m_TransferOffset = 0;
	// Byte offset into GPU buffer
	size_t m_GpuBufferOffset = 0;
	// Bytes to copy where 0 is entire buffer
	size_t m_Size = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_CopyTextureToBuffer
// Description:	Copies pixel data from a GPU texture to a DOWNLOAD transfer buffer
// ----------------------------------------------------------------
class FGpuCommand_CopyTextureToBuffer : public FGpuCommand
{
public:
	FGpuCommand_CopyTextureToBuffer() { m_Type = F_GPU_COMMAND_COPY_TEXTURE_TO_BUFFER; }

	// Source texture, must be resident
	FGpuTexture* m_pTexture = nullptr;
	// Destination transfer buffer (must be DOWNLOAD)
	FGpuTransferBuffer* m_pTransferBuffer = nullptr;
	// Mip level to copy from
	int m_MipLevel = 0;
	// Array layer to copy from (0 for non-array textures)
	int m_Layer = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuCommand_DispatchCompute
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommand_DispatchCompute : public FGpuCommand
{
public:
	FGpuCommand_DispatchCompute() { m_Type = F_GPU_COMMAND_DISPATCH_COMPUTE; }

	// Compute attributes
	const FGpuComputeAttrib* m_pComputeAttrib = nullptr;
	// If non-null, dispatch arguments are read from this buffer instead of m_GroupCount
	FGpuBuffer* m_pIndirectBuffer = nullptr;
	// Post-dispatch memory barrier flags
	uint32 m_BarrierFlags = F_GPU_BARRIER_NONE;
	// Byte offset into the indirect buffer
	uint32 m_IndirectOffset = 0;
	// Number of work groups to dispatch in X dimension
	uint32 m_GroupCountX = 1;
	// Number of work groups to dispatch in Y dimension
	uint32 m_GroupCountY = 1;
	// Number of work groups to dispatch in Z dimension
	uint32 m_GroupCountZ = 1;
};
