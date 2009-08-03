// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CANVAS
#define FRAMEWORK_CANVAS

#include <framework/base/base.h>
#include <framework/base/string.h>
#include <framework/render/texture.h>

namespace NFramework
{ 
	class CFont;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCanvasAttrib
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCanvasAttrib
	{
	public:
		CCanvasAttrib();
		~CCanvasAttrib();

		void SetTexture(const CTextureSP &Texture)			{ m_Texture = Texture; }
		void SetAddColor(const ivec4 &AddColor)				{ m_AddColor = AddColor; }
		void SetMulColor(const ivec4 &MulColor)				{ m_MulColor = MulColor; }
		void SetBlendMode(ERenderDeviceBlendMode BlendMode) { m_BlendMode = BlendMode; }

		bool operator == (const CCanvasAttrib &);

	public:
		ivec4 m_AddColor;
		ivec4 m_MulColor;

		CTextureSP m_Texture;

		ERenderDeviceBlendMode m_BlendMode : 8;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCanvas
	// Description: Utility class to draw 2D elements
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCanvas
	{
	public:
		virtual ~CCanvas() { }

		virtual void Reset() pure;
		virtual void SetTranslation(const ivec2 &Translation) pure;

		virtual void PushClipBounds(const ivec2 &MinClip, const ivec2 &MaxClip) pure;
		virtual void PopClipBounds() pure;

		virtual void DrawText(const CFont &, const ivec2 &Position, const ivec3 &Color, const char *pText) pure;
		virtual void DrawLine(const ivec2 &p0, const ivec2 &p1, const ivec4 &Color) pure;

		virtual void DrawRect(const CCanvasAttrib &, const ivec2 &Min, const ivec2 &Max) pure;
		virtual void DrawRect(const CCanvasAttrib &, const ivec2 &Min, const ivec2 &Max, const ivec2 &UVMin, const ivec2 &UVMax) pure;

		// Helper functions
		void DrawText(const CFont &Font, const ivec2 &Position, const char *pText) { DrawText(Font, Position, ivec3(0), pText); }
		void DrawText(const CFont &Font, const ivec2 &Position, const CString &Text) { DrawText(Font, Position, ivec3(0), Text.GetPtr()); }
		void DrawText(const CFont &Font, const ivec2 &Position, const ivec3 &Color, const CString &Text) { DrawText(Font, Position, Color, Text.GetPtr()); }
	};
}

#endif
