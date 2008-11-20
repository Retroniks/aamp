// ----------------------------------------------------------------
// File: guitoolbar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TOOLBAR
#define FRAMEWORK_GUI_TOOLBAR

#include <framework/base/array.h>
#include "guielement.h"

namespace NFramework
{
	namespace NGui
	{
		class CToolBar : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CToolBar, CElement);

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
			void Draw();

			void AddButton(const SButton &);

		private:
			TArray<SButton> m_Buttons;
		};
	}
}

#endif
