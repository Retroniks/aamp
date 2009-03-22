// ----------------------------------------------------------------
// File: guidraganddrop.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_DRAGANDDROP
#define FRAMEWORK_GUI_DRAGANDDROP

#include <framework/base/rtc.h>
#include <framework/base/shared_ptr.h>
#include <framework/graphics/texture.h>

namespace NFramework
{
	namespace NGui
	{
		class CSkin;
		class CRenderAdapter;

		// Drag and drop
		class CDragAndDrop : public CRuntimeClass
		{
			FW_RTC_DECLARE(CDragAndDrop, CRuntimeClass);

		public:
			virtual void Draw(CRenderAdapter *, const CSkin *, const ivec2 &Position) pure;
		};

		typedef TSharedPtr<CDragAndDrop> CDragAndDropSPtr;
	}
}

#endif