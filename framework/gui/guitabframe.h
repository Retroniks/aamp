// ----------------------------------------------------------------
// File: guitabframe.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TABFRAME
#define FRAMEWORK_GUI_TABFRAME

#include <framework/base/array.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CString;

	namespace NGui
	{
		class CTabButton;

		class CTabFrame : public CElement
		{
			typedef TSharedPtr<CTabButton> CTabButonSPtr;

			RTTI_SINGLE_INHERITANCE(CTabFrame, CElement);

		public:
			enum ETabLocation
			{
				TL_OUTSIDE,
				TL_INSIDE,
			};

		public:
			CTabFrame() : m_Draw(true), m_TabSize(100), m_NextTabPosition(0), m_TabLocation(TL_INSIDE) { }
			~CTabFrame() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void 			AddTab(const CString &);
			void 			AddElementToTab(int TabIndex, const CElementSPtr &);

			void 			SetDraw(bool Draw)					{ m_Draw = Draw; }
			void			SetTabSize(int Size)				{ m_TabSize = Size; }
			void 			SetActiveTab(int TabIndex);
			void			SetTabLocation(ETabLocation loc)	{ m_TabLocation = loc; }
			void 			SetNextTabPosition(int x)			{ m_NextTabPosition = x; }
			ivec2			GetFrameSize() const;
			ivec2			GetFrameOffset() const;

		private:
			void 			OnClickTabButton(CGuiEvent &);

		private:
			bool			m_Draw;
			int				m_TabSize;
			int				m_NextTabPosition;
			ETabLocation	m_TabLocation;

			CSkin::CImage	m_Image;

			TArray<CElementSPtr> m_TabFrames;
			TArray<CTabButonSPtr> m_TabButtons;
		};
	}
}

#endif
