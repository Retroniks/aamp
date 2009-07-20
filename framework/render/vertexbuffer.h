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
		F_DECLARE_COPYPROTECT(CIndexBuffer);

		friend class CRenderDevice;

	public:
		CIndexBuffer();
		~CIndexBuffer();

		// Creates the vertex buffer
		void Create(ERenderDeviceBufferType, ERenderDevicePrim, int nIndices);
		// Destroys the vertex buffer
		void Destroy();
		// Lock vertex buffer and returns a pointer to it's content
		uint16* Lock(ERenderDeviceAccessMode);
		// Unlock the buffer and invalidate the pointer returned by Lock
		void Unlock();

		// Returns the number of indices allocated
		int GetSize() const { return m_nIndices; }

	private:
		uint m_glIB;
		uint m_nIndices;
		uint m_Primitive;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBuffer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBuffer
	{
		F_DECLARE_COPYPROTECT(CVertexBuffer);

		friend class CRenderDevice;

	public:
		CVertexBuffer();
		~CVertexBuffer();

		// Creates the vertex buffer
		void Create(ERenderDeviceBufferType, int nBytes);
		// Destroys the vertex buffer
		void Destroy();
		// Lock vertex buffer and returns a pointer to it's content
		void* Lock(ERenderDeviceAccessMode);
		// Unlock the buffer and invalidate the pointer returned by Lock
		void Unlock();
		// Returns the number of bytes allocated
		int GetSize() const { return m_nBytes; }

	private:
		uint m_glVB;
		uint m_nBytes;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBufferAllocator
	// Description: Utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBufferAllocator
	{
		F_DECLARE_COPYPROTECT(CVertexBufferAllocator);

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
		void CommitAlloc(CVertexBuffer *, ERenderDeviceBufferType);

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
