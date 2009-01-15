// ----------------------------------------------------------------
// File: guitoolbar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TOOLBAR
#define FRAMEWORK_GUI_TOOLBAR

#include <framework/base/array.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	namespace NGui
	{
		class CToolBar : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CToolBar, CElement);

		public:
			struct SButton
			{
				SButton(int IconIndex) : m_IconIndex(IconIndex) { }

				int m_IconIndex;
			};

		public:
			CToolBar();
			~CToolBar();

			void Initialize();
			void SetProperties(const CPropertyContainer &);
			void AddButton(const SButton &);
			void Draw();

			bool OnMouseDown(const NInputKit::CMouseController &, int Button);
			bool OnMouseUp(const NInputKit::CMouseController &, int Button);
			void OnMouseLeave(const NInputKit::CMouseController &);

		private:
			int GetHotButton(const ivec2 &Position);

		private:
			int m_Spacing;
			int m_PushedButton;

			CSkin::CImage m_Image;
			TArray<SButton> m_Buttons;
		};
	}
}

#endif
