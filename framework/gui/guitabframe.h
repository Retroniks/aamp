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

		class CDefaultFrameLook : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		class CExpandFrameLook : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		class CFrame : public CElement
		{
			typedef TSharedPtr<CTabButton> CTabButonSPtr;

			RTTI_SINGLE_INHERITANCE(CFrame, CElement);

		public:
			enum ETabLocation
			{
				TL_OUTSIDE,
				TL_INSIDE,
			};

		public:
			CFrame() : m_TabSize(100), m_TabLocation(TL_INSIDE) { }
			~CFrame() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);

			void 			AddTab(const CString &);
			void 			AddElementToTab(int TabIndex, const CElementSPtr &);

			void			SetTabSize(int Size)				{ m_TabSize = Size; }
			void 			SetActiveTab(int TabIndex);
			void			SetTabLocation(ETabLocation loc)	{ m_TabLocation = loc; }
			void 			SetTabPosition(const ivec2 &p)		{ m_TabPosition = p; }
			ivec2			GetSize() const;

		private:
			void 			OnClickTabButton(CGuiEvent &);

		private:
			int				m_TabSize;
			ivec2			m_TabPosition;
			ETabLocation	m_TabLocation;

			TArray<CElementSPtr> m_TabFrames;
			TArray<CTabButonSPtr> m_TabButtons;
		};
	}
}

#endif
