// ----------------------------------------------------------------
// File: guiframe.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_FRAME
#define FRAMEWORK_GUI_FRAME

#include <framework/base/array.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CString;

	namespace NGui
	{
		class CButton;
		class CButtonEvent;

		// Default frame look
		class CFrameLookDefault : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		// Fold frame look
		class CFrameLookFold : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		// Frame class
		class CFrame : public CElement
		{
			typedef TSharedPtr<CButton> CButtonSPtr;

			FW_RTC_DECLARE(CFrame, CElement);

		public:
			enum EType
			{
				TYPE_TAB,
				TYPE_FOLD,
				MAX_TYPES
			};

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
			void 			AddElement(const CElementSPtr &, int iTab = -1);

			void			SetSize(const ivec2 &Size);
			void			SetTabSize(int Size)				{ m_TabSize = Size; }
			void 			SetActiveTab(int TabIndex);
			void			SetTabLocation(ETabLocation loc)	{ m_TabLocation = loc; }
			void 			SetTabPosition(const ivec2 &p)		{ m_TabPosition = p; }
			int				GetActiveTab() const				{ return m_ActiveTab; }
			ivec2			GetInnerSize() const;

		private:
			void			CreateLook();
			void 			OnClickTabButton(CButtonEvent);

		private:
			int				m_TabSize;
			int				m_ActiveTab;
			int				m_FoldedHeight;
			int				m_UnfoldedHeight;
			ivec2			m_TabPosition;

			EType			m_Type;
			ETabLocation	m_TabLocation;

			TArray<CButtonSPtr> m_Buttons;
			TArray<CElementSPtr> m_TabFrames;
		};
	}
}

#endif
