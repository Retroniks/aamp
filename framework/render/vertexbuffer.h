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

public:
	FRenderResource F_ALIGN(4)* m_pHandle;
	atomic_voidp m_pData;
	int32 m_nDataBytes;
	int16 m_Flags;
	ERenderDeviceUsage m_Usage;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FVertexBuffer
{
public:
	FVertexBuffer();																  
	virtual ~FVertexBuffer();

	// TBA
	void SetVertexData(void *pData);
	// Set vertex attribute stride
	void SetVertexStride(int Stride);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);

private:
	FRenderBuffer* m_pVBData;
	FRenderBuffer* m_pIBData;

	uint32 m_VertexAttribs[RD_MAX_VERTEXATTRIB];
	uint16 m_Stride;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CIndexBuffer
{
	F_CLASS_COPYPROTECT(CIndexBuffer);

	friend class FRenderDevice_OpenGL;

public:
	// Constructs an empty buffer
	CIndexBuffer();
	// Constructs a shared buffer
	CIndexBuffer(CIndexBuffer &rIB, ERenderDevicePrim, int BaseOffset, int nIndices);
	// Destructor
	~CIndexBuffer();

	// Creates buffer
	void Create(ERenderDeviceUsage, ERenderDevicePrim, int nIndices, const uint16 *pData);
	// Destroy buffer
	void Destroy();
	// Updates the content of the buffer
	void Update(int iFirst, int nIndices, const uint16 *pData);
	// Returns the number of indices allocated
	int GetSize() const { return m_Size; }

private:
	uint m_glIB;
	uint m_Size;
	uint m_glPrimitive;
	uint m_BaseOffset;
	uint m_bShared : 1;
	ERenderDeviceUsage m_Usage : 3;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CVertexBuffer
{
	F_CLASS_COPYPROTECT(CVertexBuffer);

	friend class FRenderDevice_OpenGL;

public:
	// Constructs an empty buffer
	CVertexBuffer();
	// Constructs a shared buffer
	CVertexBuffer(CVertexBuffer &rVB, int BaseOffset, int nBytes);
	// Destructor
	~CVertexBuffer();

	// Creates buffer
	void Create(ERenderDeviceUsage, int nBytes, const void *pData);
	// Destroy buffer
	void Destroy();
	// Updates the content of the buffer
	void Update(int Offset, int nBytes, const void *pData);
	// Returns the number of bytes allocated
	int GetSize() const { return m_Size; }

	// Template version of Create
	template <typename T> void Create(ERenderDeviceUsage Usage, int nV, const T *pV)
	{
		Create(Usage, nV*sizeof(T), (void*)pV);
	}

protected:
	uint m_glVB;
	uint m_Size;
	uint m_BaseOffset;
	uint m_bShared : 1;
	ERenderDeviceUsage m_Usage : 3;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CUniformBuffer
{
	F_CLASS_COPYPROTECT(CUniformBuffer);

	friend class FRenderDevice_OpenGL;

public:
	// Constructs an empty buffer
	CUniformBuffer();
	// Constructs a shared buffer
	CUniformBuffer(CUniformBuffer &rUB, int BaseOffset, int nBytes);
	// Destructor
	~CUniformBuffer();

	// Creates buffer
	void Create(ERenderDeviceUsage, int nBytes, const void *pData);
	// Destroy buffer
	void Destroy();
	// Updates the content of the buffer
	void Update(int Offset, int nBytes, const void *pData);
	// Returns the number of bytes allocated
	int GetSize() const { return m_Size; }

	template <typename T> int Update(int Offset, const T &Value) { Update(Offset, sizeof(T), &Value); return Offset+sizeof(T); }
	template <> int Update(int Offset, const vec3 &Value) { vec4 Value4(Value, 0.0); Update(Offset, sizeof(Value4), &Value4); return Offset+sizeof(Value4); }

private:
	uint m_glUB;
	uint m_Size;
	uint m_BaseOffset;
	uint m_bShared : 1;
	ERenderDeviceUsage m_Usage : 3;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CRenderBufferPool
// Description: Utility class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CRenderBufferPool
{
	F_CLASS_COPYPROTECT(CRenderBufferPool);

public:
	CRenderBufferPool(int MaxBuffers, int VBSize, int IBSize, int UBSize);
	~CRenderBufferPool();

	// Clear memory
	void Clear();
	// Allocate a dynamic index buffer
	CIndexBuffer* AllocIndexBuffer(ERenderDevicePrim, int nIndices);
	// Allocate a dynamic vertex buffer
	CVertexBuffer* AllocVertexBuffer(int nBytes);
	// Allocate a dynamic uniform buffer
	CUniformBuffer* AllocUniformBuffer(int nBytes);
	// Allocate a dynamic uniform buffer
	CUniformBuffer* AllocUniformBuffer(int nMat4, int nVec4, int nVec3, int nVec2, int nFloat);

private:
	CIndexBuffer m_IB[2];
	CVertexBuffer m_VB[2];
	CUniformBuffer m_UB[2];
	CIndexBuffer* m_pIBPool;
	CVertexBuffer* m_pVBPool;
	CUniformBuffer* m_pUBPool;

	int32 m_nIB;
	int32 m_nVB;
	int32 m_nUB;
	int32 m_IBOffset;
	int32 m_VBOffset;
	int32 m_UBOffset;
	int32 m_iBuffer;
	int32 m_MaxBuffers;
	int32 m_Alignment;
};

#endif
