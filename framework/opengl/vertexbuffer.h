// ----------------------------------------------------------------
// File: vertexarray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_VERTEX_ARRAY
#define FRAMEWORK_VERTEX_ARRAY

#include <framework/func/vector.h>

namespace NMath
{
	template <typename> class TVector2;
	template <typename> class TVector3;
	template <typename> class TVector4;
}

typedef NMath::TVector2<fp32> vec2;
typedef NMath::TVector3<fp32> vec3;
typedef NMath::TVector4<fp32> vec4;

namespace NFramework
{
	//
	// Vertex Array
	//
	class CVertexArray
	{
	public:
		enum
		{
			EMode_Indexed,
			EMode_Dumb,

			EPrimitive_Points					= 0x0000,	// From gl.h
			EPrimitive_Lines					= 0x0001,	// From gl.h
			EPrimitive_LineLoop					= 0x0002,	// From gl.h
			EPrimitive_LineStrip				= 0x0003,	// From gl.h
			EPrimitive_Triangles				= 0x0004,	// From gl.h
			EPrimitive_TriangleStrip			= 0x0005,	// From gl.h
			EPrimitive_TriangleFan				= 0x0006,	// From gl.h
			EPrimitive_Quads					= 0x0007,	// From gl.h
			EPrimitive_QuadStrip				= 0x0008,	// From gl.h
			EPrimitive_ConvexPolygon			= 0x0009,	// From gl.h

			EAttributeChannel_Normal			= 0x8075,	// From gl.h
			EAttributeChannel_TexCoord			= 0x8078,	// From gl.h
			EAttributeChannel_Color				= 0x8076	// From gl.h
		};

		//
		// Vertex Attribute
		//
		class CAttribute
		{
		public:
			CAttribute() : m_Enabled(true)															{ }
			virtual ~CAttribute() { }

			void				SetEnabled(bool b)													{ m_Enabled = b; }

			bool				IsEnabled()													const	{ return m_Enabled; }
			uint16				GetChannel()												const	{ return m_Channel; }
			uint8				GetSize()													const	{ return m_Size; }
			uint8				GetIndex()													const	{ return m_Index; }

			const vec2&			GetVector2(int i)											const	{ return *(vec2*)&m_pData[m_Size * i]; }
			const vec3&			GetVector3(int i)											const	{ return *(vec3*)&m_pData[m_Size * i]; }
			const vec4&			GetVector4(int i)											const	{ return *(vec4*)&m_pData[m_Size * i]; }
			vec2&				GetVector2(int i)													{ return *(vec2*)&m_pData[m_Size * i]; }
			vec3&				GetVector3(int i)													{ return *(vec3*)&m_pData[m_Size * i]; }
			vec4&				GetVector4(int i)													{ return *(vec4*)&m_pData[m_Size * i]; }

			fp32*				m_pData;

			bool				m_Enabled;
			uint16				m_Channel;
			uint8				m_Index;
			uint8				m_Size;
		};

		CVertexArray();
		~CVertexArray();

		void					Clear();
		void					Render() const;
		void					RenderNoAttributes() const;
		void					AddAttribute(CAttribute *a)											{ m_Attributes.InsertLast(a); }
	
		void					SetMode(uint8);
		void					SetPrimitive(uint8);
		void					SetIndexArray(const uint16 *pData, int Count);
		void					SetVertexArray(const fp32 *pData, int Components, int Count = 0);

		uint8					GetMode()													const	{ return m_Mode; }
		uint8					GetPrimitive()												const	{ return m_Primitive; }
		int						GetAttributeCount()											const	{ return m_Attributes.GetLength(); }
		const fp32*				GetVertexArray()											const	{ return m_pVertexArray; }
		const CAttribute*		GetAttribute(int i)											const	{ return m_Attributes[i]; }
		CAttribute*				GetAttribute(int i)													{ return m_Attributes[i]; }

	private:
		int8					m_Mode;
		int8					m_Primitive;

		uint32					m_IndexCount;
		uint32					m_VertexCount;
		uint8					m_VertexComponents; // 2, 3, 4
		const uint16*			m_pIndexArray;
		const fp32*				m_pVertexArray;
		TVector<CAttribute*>	m_Attributes;
	};
}

#endif
