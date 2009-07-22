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
	// Class:		CCanvas
	// Description: Utility class to draw 2D elements
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCanvas
	{
	public:
		virtual ~CCanvas() { }

		virtual void Reset() pure;

		virtual void PushClipBounds(const ivec2 &MinClip, const ivec2 &MaxClip) pure;
		virtual void PopClipBounds() pure;

		virtual void SetTexture(const CTextureSP &) pure;
		virtual void SetAddColor(const ivec4 &Color) pure;
		virtual void SetMulColor(const ivec4 &Color) pure;
		virtual void SetAlphaBlend(bool bAlphaBlend) pure;
		virtual void SetTranslation(const ivec2 &Translation) pure;

		virtual void DrawText(const CFont &, const ivec2 &Position, const char *pText) pure;
		virtual void DrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
		virtual void DrawLine(int x0, int y0, int x1, int y1, const ivec4 &Color) pure;

		// Helper functions
		void DrawText(const CFont &Font, const ivec2 &Position, const CString &Text) { DrawText(Font, Position, Text.GetPtr()); }
	};
}

#endif
