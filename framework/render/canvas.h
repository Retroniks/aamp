// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CANVAS
#define FRAMEWORK_CANVAS

#include <framework/math/rect.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>
#include <framework/render/renderdevice.h>

namespace NFramework
{ 
	class CFont;
	class CString;

	typedef TRect<int> CCanvasRect;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCanvas
	// Description: Interface for drawing 2D elements
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCanvas
	{
	public:
		virtual ~CCanvas() { }

		virtual void Reset() pure;
		virtual void SetTranslation(const ivec2 &Translation) pure;

		virtual void PushScissor(const ivec2 &MinClip, const ivec2 &MaxClip) pure;
		virtual void PopScissor() pure;

		virtual void DrawText(CFont *, const ivec2 &Position, const CColor &Color, const CString &Text, int Size = 16, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
		virtual void DrawLine(const ivec2 &p0, const ivec2 &p1, const CColor &Color, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
		virtual void DrawRect(const CCanvasRect &Rect, const CColor &, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
		virtual void DrawTexture(const CCanvasRect &Rect, const CTextureSP &, const CColor & = COLOR_WHITE, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;
		virtual void DrawTexture(const CCanvasRect &Rect, const CCanvasRect &UvRect, const CTextureSP &, const CColor & = COLOR_WHITE, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) pure;

		// Helper functions
		void DrawText(CFont *pFont, const ivec2 &Position, const CString &Text, int Size = 16) { DrawText(pFont, Position, CColor(0, 0, 0, 255), Text, Size); }
	};
}

#endif
