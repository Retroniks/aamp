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

class FString;

class FGTKButton;
class FGTKButtonEvent_Click;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKFrameLook_Default
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKFrameEvent_ChangeTab : public FGTKEvent
{
public:
	FGTKFrameEvent_ChangeTab(FGTKElementSP Source, int iTab) : FGTKEvent(Source), m_iTab(iTab) { }

	int m_iTab;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKFrameLook_Default
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKFrameLook_Default : public FGTKElementLook
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	virtual void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data);

private:
	FGTKSkinPart m_SkinPart;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKFrameLook_Fold
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKFrameLook_Fold : public FGTKElementLook
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	virtual void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data);

private:
	FGTKSkinPart m_SkinPart;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKFrame : public FGTKElement
{
	typedef FSharedPtr<FGTKButton> LButtonSP;
	typedef FSignal1<FGTKFrameEvent_ChangeTab> LSignalOnChangeTab;

	F_CLASS_DECLARE(FGTKFrame, FGTKElement);

public:
	enum LStyle
	{
		STYLE_TAB_ALIGN_RIGHT	= F_BIT(STYLE_EXTENDED_BIT+0),	// Tabs will be aligned to the right instead of left
		STYLE_TAB_OUTSIDE		= F_BIT(STYLE_EXTENDED_BIT+1),	// Tabs will be added to the parent instead of this frame
		STYLE_FOLDABLE			= F_BIT(STYLE_EXTENDED_BIT+2),	// Frame can be fold up and down
		STYLE_UNFOLDED			= F_BIT(STYLE_EXTENDED_BIT+3),	// If currently unfolded
	};

public:
	FGTKFrame();
	~FGTKFrame() { }

	void				OnCreate(FGTKSystem* pRoot);
	void				OnProperties(const FRegistry<>& );
	void				OnPaint(FCanvas* pCanvas);

	int 				AddTab(const FString&);
	void 				AddChild(const FGTKElementSP&, int iTab = -1);

	void 				SetActiveTab(int TabIndex);
	void 				SetTabOffset(const ivec2& p)		{ m_TabOffset = p; }
	ivec2				GetInnerSize() const;
	LButtonSP			GetTabButton(int i) const			{ return m_Buttons[i]; }

	LSignalOnChangeTab	Signal_OnChangeTab;

private:
	void				CreateLook();
	void 				OnClickTabButton(FGTKButtonEvent_Click);

private:
	bool				m_bFolded;

	int16				m_iActiveTab;
	int16				m_FoldUpHeight;
	int16				m_FoldDownHeight;
	ivec2				m_TabOffset;

	FArray<LButtonSP>	m_Buttons;
	FArray<FGTKElementSP> m_TabFrames;
};

#endif
