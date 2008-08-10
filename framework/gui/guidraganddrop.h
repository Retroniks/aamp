// ----------------------------------------------------------------
// File: guidraganddrop.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_DRAGANDDROP
#define FRAMEWORK_GUI_DRAGANDDROP

#include <framework/base/rtti.h>
#include <framework/base/shared_ptr.h>
#include <framework/graphics/texture.h>

namespace NFramework
{
	class CGuiSkin;
	class CGuiRenderAdapter;

	// Drag and drop
	class CGuiDragAndDrop : public CRtti
	{
	public:
		virtual void Draw(CGuiRenderAdapter *, const CGuiSkin *, const ivec2 &Position) pure;
	};

	typedef TSharedPtr<CGuiDragAndDrop> CGuiDragAndDropSPtr;
}

#endif