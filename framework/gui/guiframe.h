// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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
		class CButtonEvent_Click;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFrameLook_Default
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFrameEvent_ChangeTab : public CGuiEvent
		{
		public:
			CFrameEvent_ChangeTab(CElementSP Source, int iTab) : CGuiEvent(Source), m_iTab(iTab) { }

			int m_iTab;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFrameLook_Default
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFrameLook_Default : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFrameLook_Fold
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFrameLook_Fold : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			virtual void Draw(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size, uint32 Data);

		private:
			CSkin::CImage m_Image;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFrame
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFrame : public CElement
		{
			typedef TSharedPtr<CButton> CButtonSP;
			typedef TSignal1<CFrameEvent_ChangeTab> CSignalOnChangeTab;

			F_RTC_DECLARE(CFrame, CElement);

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
			CFrame();
			~CFrame() { }

			void				Initialize();
			void				SetProperties(const CPropertyContainer &);

			int 				AddTab(const CString &);
			void 				AddElement(const CElementSP &, int iTab = -1);

			void				SetTabSize(int Size)				{ m_TabSize = Size; }
			void 				SetActiveTab(int TabIndex);
			void				SetTabLocation(ETabLocation loc)	{ m_TabLocation = loc; }
			void 				SetTabPosition(const ivec2 &p)		{ m_TabPosition = p; }
			int					GetActiveTab() const				{ return m_iActiveTab; }
			ivec2				GetInnerSize() const;

			CSignalOnChangeTab	Signal_OnChangeTab;

		private:
			void				CreateLook();
			void 				OnClickTabButton(CButtonEvent_Click);

		private:
			int					m_TabSize;
			int					m_iActiveTab;
			int					m_FoldedHeight;
			int					m_UnfoldedHeight;
			ivec2				m_TabPosition;

			EType				m_Type;
			ETabLocation		m_TabLocation;

			TArray<CButtonSP>	m_Buttons;
			TArray<CElementSP>	m_TabFrames;
		};
	}
}

#endif
