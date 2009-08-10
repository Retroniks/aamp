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
		CIndexBuffer();
		~CIndexBuffer();

		// Creates the vertex buffer
		void Create(ERenderDeviceUsage, ERenderDevicePrim, int nIndices, const uint16 *pData);
		// Updates the content of the buffer
		void Update(int Offset, int nIndices, const void *pData);
		// Destroys the vertex buffer
		void Destroy();
		// Map the buffer to main memory
		uint16* Map(ERenderDeviceMap);
		// Unmap the buffer and invalidate the pointer returned by Map
		void Unmap();
		// Returns the number of indices allocated
		int GetSize() const { return m_nIndices; }

	private:
		uint m_glIB;
		uint m_nIndices;
		uint m_Primitive;
		ERenderDeviceUsage m_Usage : 8;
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
		CVertexBuffer();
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
		int GetSize() const { return m_nBytes; }

	private:
		uint m_glVB;
		uint m_nBytes;
		ERenderDeviceUsage m_Usage : 8;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBufferAllocator
	// Description: Utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBufferAllocator
	{
		F_CLASS_COPYPROTECT(CVertexBufferAllocator);

		enum
		{
			ALIGNMENT = 4
		};

	public:
		CVertexBufferAllocator() : m_nBytes(0) { }
		~CVertexBufferAllocator() { }

		// Allocate
		template <typename T> int Alloc(int n);
		// Perform the allocation
		void CommitAlloc(CVertexBuffer *, ERenderDeviceUsage);

	private:
		int32 m_nBytes;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		Alloc
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	int CVertexBufferAllocator::Alloc(int n)
	{
		int Size = sizeof(T)*n + (ALIGNMENT-1);
		int Offset = m_nBytes;

		m_nBytes += Size;

		return (Offset + (ALIGNMENT-1)) & ~(ALIGNMENT-1);
	}
}

#endif
