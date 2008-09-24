// ----------------------------------------------------------------
// File: guimenubar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_MENUBAR
#define FRAMEWORK_GUI_MENUBAR

#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	namespace NGui
	{
		class CMenu : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CMenu, CElement);

		public:
		private:
			CString m_Text;
		};

		class CMenuBar : public CElement
		{
			RTTI_SINGLE_INHERITANCE(CMenuBar, CElement);

		public:
			void Initialize();
			void SetProperties(const CPropertyContainer &);
			void Draw();

		private:
			CSkin::CImage m_Image;
			TArray<CMenu> m_Menus;
		};
	}
}

#endif
