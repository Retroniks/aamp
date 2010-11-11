// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_WINDOW
#define FRAMEWORK_GTK_WINDOW

#include <framework/base/registry.h>
#include "guisystem.h"
#include "guibutton.h"

class FGTKEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKWindowLook_Standard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKWindowLook_Standard : public FGTKElementLook
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data);

	ivec2 m_CaptionOffset;

	FGTKSkinPart m_SkinPart_Form;
	FGTKSkinPart m_SkinPart_TitleBar;
	FGTKSkinPart m_SkinPart_TitleBarActive;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKWindow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKWindow : public FGTKElement
{
	F_CLASS_DECLARE(FGTKWindow, FGTKElement);

	typedef FSignal1<FGTKButtonEvent_Click> CSignalClick;

public:
	enum EState
	{
		STATE_DEFAULT,
		STATE_MOVING,
		STATE_RESIZING
	};

	enum LStyle
	{
		STYLE_CENTERED	= F_BIT(STYLE_EXTENDED_BIT+0),
		STYLE_MOVABLE	= F_BIT(STYLE_EXTENDED_BIT+1),
		STYLE_RESIZABLE	= F_BIT(STYLE_EXTENDED_BIT+2)
	};

public:
	FGTKWindow();
	virtual ~FGTKWindow() { }

	void			OnCreate(FGTKSystem* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			Close();

	void			SetSize(const ivec2&);
	void			SetCaption(const FString& s) { m_Caption = s;}
	int				GetDrawBuffer() const { return m_DrawBuffer; }
	const FString&	GetCaption() const { return m_Caption; }

	CSignalClick	Signal_OnClose;

protected:
	void			OnMouseLeave(const CMouse&);
	bool			OnMouseClick(const CMouse& Mouse, int);
	bool			OnMouseRelease(const CMouse&, int);
	bool			OnMouseMove(const CMouse&);

	void			CreateDrawBuffer();

private:
	int				m_DrawBuffer;

	EState			m_State;
	ivec2			m_MinSize;
	FString			m_Caption;
};

#endif
