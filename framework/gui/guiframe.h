// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_FRAME
#define FRAMEWORK_GTK_FRAME

#include <framework/base/array.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CString;

	class CGTK_Button;
	class CGTK_ButtonEvent_Click;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_FrameLook_Default
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_FrameEvent_ChangeTab : public CGTK_Event
	{
	public:
		CGTK_FrameEvent_ChangeTab(CGTK_ElementSP Source, int iTab) : CGTK_Event(Source), m_iTab(iTab) { }

		int m_iTab;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_FrameLook_Default
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_FrameLook_Default : public CGTK_ElementLook
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		virtual void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data);

	private:
		CGTK_SkinPart m_SkinPart;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_FrameLook_Fold
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_FrameLook_Fold : public CGTK_ElementLook
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		virtual void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data);

	private:
		CGTK_SkinPart m_SkinPart;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Frame
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Frame : public CGTK_Element
	{
		typedef TSharedPtr<CGTK_Button> CButtonSP;
		typedef TSignal1<CGTK_FrameEvent_ChangeTab> CSignalOnChangeTab;

		F_CLASS_DECLARE(CGTK_Frame, CGTK_Element);

	public:
		enum EType
		{
			TYPE_TAB,
			TYPE_FOLD,
			MAX_TYPES
		};

		enum EFlag
		{
			FLAG_TAB_ALIGN_RIGHT	= F_BIT(USERFLAGS_BIT+0),	// Tabs will be aligned to the right instead of left
			FLAG_TAB_OUTSIDE		= F_BIT(USERFLAGS_BIT+1),	// Tabs will be added to the parent instead of this frame
		};

	public:
		CGTK_Frame();
		~CGTK_Frame() { }

		void				Initialize();
		void				SetProperties(const CRegistry &);
		void				Draw();

		int 				AddTab(const CString &);
		void 				AddElement(const CGTK_ElementSP &, int iTab = -1);

		void 				SetActiveTab(int TabIndex);
		void 				SetTabOffset(const ivec2 &p)		{ m_TabOffset = p; }
		ivec2				GetInnerSize() const;
		CButtonSP			GetTabButton(int i) const			{ return m_Buttons[i]; }

		CSignalOnChangeTab	Signal_OnChangeTab;

	private:
		void				CreateLook();
		void 				OnClickTabButton(CGTK_ButtonEvent_Click);

	private:
		int16				m_iActiveTab;
		int16				m_FoldedHeight;
		int16				m_UnfoldedHeight;
		ivec2				m_TabOffset;

		EType				m_Type;

		TArray<CButtonSP>	m_Buttons;
		TArray<CGTK_ElementSP>	m_TabFrames;
	};
}

#endif
