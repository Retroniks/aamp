// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_VERTEXBUFFER_H
#define FRAMEWORK_VERTEXBUFFER_H

#include "renderdevice.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderBuffer
{
	F_CLASS_COPYPROTECT(FRenderBuffer);

	struct LBufferData
	{
		atomic_voidp m_pSysMem;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
	};

public:
	FRenderBuffer();
	~FRenderBuffer();

	// Create buffer
	void Create(FRD_BufferType BufferType, ERenderDeviceUsage Usage, int Flags, int ByteWidth, void* pData = 0x0);
	// Create a subset buffer
	void Create(FRenderBuffer* pSuperBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer with some system memory data
	void Update(void* pData, int ByteOffset = 0, int ByteWidth = -1);

public:
	FRenderResource F_ALIGN(4)* m_pResource;
	FRenderBuffer* m_pSuper; // If non-zero this is a subset to a larger buffer
	LBufferData m_BufferData; // Used to update buffer content

	ERenderDeviceUsage m_Usage;
	FRD_BufferType m_Type;

	int32 m_ByteOffset;
	int32 m_ByteWidth;
	int16 m_Flags;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderGeometry
{
public:
	FRenderGeometry();																  
	~FRenderGeometry();

	// Set geometry and primitive topology
	void Create(ERenderDevicePrimitive, int Flags, FRenderBuffer* pVB, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(ERenderDevicePrimitive, int Flags, FRenderBuffer* pVB, FRenderBuffer* pIB, int Stride, int iFirst, int nCount);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComponents, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FRenderBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FRenderBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FRenderBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FRenderBuffer* GetVertexBuffer() const { return m_pVB; }

public:
	ERenderDevicePrimitive m_Primitive;

	FRenderBuffer* m_pIB; // Index buffer
	FRenderBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[RD_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	uint16 m_Flags;
};

#endif
