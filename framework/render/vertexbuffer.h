// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_VERTEXBUFFER
#define FRAMEWORK_VERTEXBUFFER

#include "renderdevice.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CIndexBuffer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CIndexBuffer
	{
		F_CLASS_COPYPROTECT(CIndexBuffer);

		friend class CRenderDevice;

	public:
		// Constructs an empty buffer
		CIndexBuffer();
		// Constructs a shared buffer
		CIndexBuffer(CIndexBuffer &rIB, ERenderDevicePrim, int BaseOffset, int nIndices);
		~CIndexBuffer();

		// Creates the vertex buffer
		void Create(ERenderDeviceUsage, ERenderDevicePrim, int nIndices, const uint16 *pData);
		// Updates the content of the buffer
		void Update(int iFirst, int nIndices, const uint16 *pData);
		// Destroys the vertex buffer
		void Destroy();
		// Map the buffer to main memory
		uint16* Map(ERenderDeviceMap);
		// Unmap the buffer and invalidate the pointer returned by Map
		void Unmap();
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

		friend class CRenderDevice;

	public:
		// Constructs an empty buffer
		CVertexBuffer();
		// Constructs a shared buffer
		CVertexBuffer(CVertexBuffer &rVB, int BaseOffset, int nBytes);
		~CVertexBuffer();

		// Creates the vertex buffer
		void Create(ERenderDeviceUsage, int nBytes, const void *pData);
		// Updates the content of the buffer
		void Update(int Offset, int nBytes, const void *pData);
		// Destroys the vertex buffer
		void Destroy();
		// Map the buffer to main memory
		void* Map(ERenderDeviceMap);
		// Unmap the buffer and invalidate the pointer returned by Map
		void Unmap();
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
	// Class:		CVertexBufferPool
	// Description: Utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBufferPool
	{
		F_CLASS_COPYPROTECT(CVertexBufferPool);

		enum
		{
			ALIGNMENT	= 32,
			IB_SIZE		= 128*1024,
			VB_SIZE		= 1024*1024,
			MAX_BUFFERS	= 1024,
		};

	public:
		CVertexBufferPool();
		~CVertexBufferPool();

		// Clear memory
		void Clear();
		// Allocate a dynamic index buffer
		CIndexBuffer* AllocDynamicIB(ERenderDevicePrim, int nIndices);
		// Allocate a dynamic vertex buffer
		CVertexBuffer* AllocDynamicVB(int nBytes);

		// Template version of AllocDynamicVB
		template <typename T> CVertexBuffer* AllocDynamicVB(int nV) { return AllocDynamicVB(nV*sizeof(T)); }

	private:
		CIndexBuffer m_IB;
		CVertexBuffer m_VB;
		CIndexBuffer* m_pIBPool;
		CVertexBuffer* m_pVBPool;
		int32 m_nIB;
		int32 m_nVB;
		int32 m_IBOffset;
		int32 m_VBOffset;
	};
}

#endif
