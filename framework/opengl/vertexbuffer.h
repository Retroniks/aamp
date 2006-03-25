// ----------------------------------------------------------------
// File: vertexbuffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __VERTEX_BUFFER_H__
#define __VERTEX_BUFFER_H__

#include <framework/func/vector.h>

namespace NFramework
{
	//
	// Vertex Buffer
	//
	class CVertexBuffer
	{
	public:
		enum
		{
			EMode_Indexed,
			EMode_Dumb,

			EPrimitive_Points					= 0x0000,	// From device.h
			EPrimitive_Lines					= 0x0001,	// From device.h
			EPrimitive_LineLoop					= 0x0002,	// From device.h
			EPrimitive_LineStrip				= 0x0003,	// From device.h
			EPrimitive_Triangles				= 0x0004,	// From device.h
			EPrimitive_TriangleStrip			= 0x0005,	// From device.h
			EPrimitive_TriangleFan				= 0x0006,	// From device.h
			EPrimitive_Quads					= 0x0007,	// From device.h
			EPrimitive_QuadStrip				= 0x0008,	// From device.h
			EPrimitive_ConvexPolygon			= 0x0009,	// From device.h

			EAttributeChannel_Normal			= 0x8075,	// From device.h
			EAttributeChannel_TexCoord			= 0x8078,	// From device.h
			EAttributeChannel_Color				= 0x8076,	// From device.h

		};

		//
		// Vertex Attribute
		//
		class CAttribute
		{
		public:
			uint16				m_Channel;
			uint8				m_Index;
			uint8				m_Size;
			fp32*				m_pData;
		};

		//
		CVertexBuffer();
		~CVertexBuffer();

		void					Clear();
		void					Render();
		void					RenderNoAttributes();
		void					AddAttribute(const fp32 *_pData, int _Size, int _Index);

		void					SetMode(uint8);
		void					SetPrimitive(uint8);
		void					SetIndexBuffer(const uint16 *_pData, int _Count);
		void					SetVertexBuffer(const fp32 *_pData, int _Components, int _Count);

		uint8					GetMode()													const	{ return m_Mode; }
		uint8					GetPrimitive()												const	{ return m_Primitive; }
		const fp32*				GetVertexBuffer()											const	{ return m_pVertexBuffer; }

	private:
		int8					m_Mode;
		int8					m_Primitive;

		uint32					m_IndexCount;
		uint32					m_VertexCount;
		uint8					m_VertexComponents; // 2, 3, 4
		const uint16*			m_pIndexBuffer;
		const fp32*				m_pVertexBuffer;
		TVector<CAttribute>		m_Attributes;
	};
}

#endif
