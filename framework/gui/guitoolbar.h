// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_TOOLBAR
#define FRAMEWORK_GUI_TOOLBAR

#include <framework/base/array.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	namespace NGui
	{
		class CToolBarEvent : public CGuiEvent
		{
		public:
			CToolBarEvent(CElementSP Source, int iButton) : CGuiEvent(Source), m_iButton(iButton) { }

			int m_iButton;
		};

		class CToolBar : public CElement
		{
			F_RTC_DECLARE(CToolBar, CElement);

			struct SButton
			{
				SButton(int iIcon, int Width) : m_iIcon(iIcon), m_Width(Width) { }

				int m_iIcon;
				int m_Width;
			};

			typedef TSignal1<CToolBarEvent> CSignalClick;

		public:
			CToolBar();
			~CToolBar();

			void Initialize();
			void SetProperties(const CPropertyContainer &);
			void AddButton(int iIcon, int Width = 32);
			void Draw();

			bool OnMouseClick(const NInputKit::CMouseController &, int Button);
			bool OnMouseRelease(const NInputKit::CMouseController &, int Button);
			void OnMouseLeave(const NInputKit::CMouseController &);

			CSignalClick Signal_OnClick;

		private:
			int GetHotButton(const ivec2 &Position);

		private:
			int m_Spacing;
			int m_iPushedButton;

			CSkin::CSkinPart m_Image;
			TArray<SButton> m_Buttons;
		};
	}
}

#endif
