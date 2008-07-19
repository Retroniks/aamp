// ----------------------------------------------------------------
// File: guirenderadapter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIRENDERADAPTER
#define FRAMEWORK_GUIRENDERADAPTER

#include <framework/base/base.h>
#include <framework/graphics/texture.h>

namespace NFramework
{
	class CGuiSkin;
	class CBitmapFont;

	class CGuiRenderAdapter
	{
	public:
		virtual ~CGuiRenderAdapter() { }

		virtual void Reset() { }
		virtual void SetTranslation(const ivec2 &Translation) pure;
		virtual void SetClipBounds(const ivec2 &Min, const ivec2 &Max) pure;

		// Text output
		virtual void DrawText(const CBitmapFont &, int x, int y, const char *pText) pure;

		// Brushes
		virtual void DrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
		virtual void DrawRect(const CTextureSPtr &, int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
	};
}

#endif
