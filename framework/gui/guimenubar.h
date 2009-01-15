// ----------------------------------------------------------------
// File: guimenubar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_MENUBAR
#define FRAMEWORK_GUI_MENUBAR

#include <framework/base/podarray.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	namespace NGui
	{
		class CMenu : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CMenu, CElement);

		public:
			void SetCaption(const CString &Caption) { m_Caption = Caption; }
			const CString& GetCaption() const { return m_Caption; }

		private:
			CString m_Caption;
		};

		class CMenuBar : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CMenuBar, CElement);

		public:
			CMenuBar();
			~CMenuBar();

			void Initialize();
			void SetProperties(const CPropertyContainer &);
			void Draw();

			bool OnMouseMove(const NInputKit::CMouseController &);

			void AddMenu(CMenu *);

		private:
			int m_SelectedMenu;

			CSkin::CImage m_Image;
			TPodArray<CMenu*> m_Menus;
		};
	}
}

#endif
