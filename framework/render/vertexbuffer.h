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
	void Create(ERenderDevicePrimitive, int Flags, FRenderBuffer* pVB, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(ERenderDevicePrimitive, int Flags, FRenderBuffer* pVB, FRenderBuffer* pIB, int iFirst, int nCount);
	// Set vertex attribute stride
	void SetVertexStride(int Stride);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FRenderBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FRenderBuffer* GetVertexBuffer() { return m_pVB; }

public:
	ERenderDevicePrimitive m_Primitive;

	FRenderBuffer* m_pIB; // Index buffer
	FRenderBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[RD_MAX_VERTEXATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	uint16 m_Flags;
};



// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CIndexBuffer
{
	F_CLASS_COPYPROTECT(CIndexBuffer);

	friend class FRenderDevice_GL;

public:
	// Constructs an empty buffer
	CIndexBuffer();
	// Constructs a shared buffer
	CIndexBuffer(CIndexBuffer &rIB, ERenderDevicePrimitive, int BaseOffset, int nIndices);
	// Destructor
	~CIndexBuffer();

	// Creates buffer
	void Create(ERenderDeviceUsage, ERenderDevicePrimitive, int nIndices, const uint16 *pData);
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

	friend class FRenderDevice_GL;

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

	friend class FRenderDevice_GL;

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
	CIndexBuffer* AllocIndexBuffer(ERenderDevicePrimitive, int nIndices);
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
