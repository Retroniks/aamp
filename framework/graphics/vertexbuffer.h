// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_VERTEXBUFFER
#define FRAMEWORK_VERTEXBUFFER

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBuffer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBuffer
	{
	public:
	private:
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBufferAllocator
	// Description: Utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRD_VertexBufferAllocator
	{
		enum
		{
			ALIGN = 4
		};

	public:
		template <typename T> int Alloc(int n)
		{
			int Size = sizeof(T)*n + (ALIGN-1);
			int Offset = m_nBytes;

			m_nBytes += Size;

			return (Offset + (ALIGN-1)) & ~(ALIGN-1);
		}

		TSharedPtr<CVertexBuffer> CommitAlloc();

	private:
		int32 m_nBytes;
	};
}

#endif
