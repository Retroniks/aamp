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

			enum EFlag
			{
				FLAG_ALIGN_RIGHT	= F_BIT(USERFLAGS_BIT+0),	// Tabs will be aligned to the right instead of left
				FLAG_PARENT_TABS	= F_BIT(USERFLAGS_BIT+1),	// Tabs will be added to the parent instead of this frame
			};

		public:
			CFrame();
			~CFrame() { }

			void				Initialize();
			void				SetProperties(const CPropertyContainer &);
			void				Draw();

			int 				AddTab(const CString &);
			void 				AddElement(const CElementSP &, int iTab = -1);

			void 				SetActiveTab(int TabIndex);
			void 				SetTabOffset(const ivec2 &p)		{ m_TabOffset = p; }
			ivec2				GetInnerSize() const;
			CButtonSP			GetTabButton(int i) const			{ return m_Buttons[i]; }

			CSignalOnChangeTab	Signal_OnChangeTab;

		private:
			void				CreateLook();
			void 				OnClickTabButton(CButtonEvent_Click);

		private:
			int16				m_iActiveTab;
			int16				m_FoldedHeight;
			int16				m_UnfoldedHeight;
			ivec2				m_TabOffset;

			EType				m_Type;

			TArray<CButtonSP>	m_Buttons;
			TArray<CElementSP>	m_TabFrames;
		};
	}
}

#endif
