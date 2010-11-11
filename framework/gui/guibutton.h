// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_BUTTON
#define FRAMEWORK_GTK_BUTTON

#include <framework/base/registry.h>
#include "guisystem.h"
#include "guievent.h"

class FGTKButton;

typedef FWeakPtr<FGTKButton> CButtonWP;
typedef FSharedPtr<FGTKButton> CButtonSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKButtonLook_Standard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKButtonLook_Standard : public FGTKElementLook
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data);
	ivec2 GetSize() const { return m_SkinPart_ButtonUp.GetSize(); }

	FGTKSkinPart m_SkinPart_ButtonUp;
	FGTKSkinPart m_SkinPart_ButtonDown;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKButtonLook_Toggle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKButtonLook_Toggle : public FGTKButtonLook_Standard
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKButtonLook_Tab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKButtonLook_Tab : public FGTKButtonLook_Standard
{
public:
	static FGTKElementLook* Create(const FGTKSkin*);
	void OnPaint(FCanvas*, FGTKSkin*, const ivec2& Position, const ivec2& Size, uint32 Data);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKButtonEvent_Click
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKButtonEvent_Click : public FGTKEvent
{
public:
	FGTKButtonEvent_Click(FGTKElementSP Source, bool bDown) : FGTKEvent(Source), m_bDown(bDown) { }

	bool IsDown() const { return m_bDown; }

private:
	bool m_bDown;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKButton : public FGTKElement
{
	F_CLASS_DECLARE(FGTKButton, FGTKElement);

	typedef FSignal1<FGTKButtonEvent_Click> CSignalClick;

public:
	enum EType
	{
		TYPE_STANDARD,
		TYPE_TOGGLE,
		TYPE_TAB,
		MAX_TYPES
	};

public:
	FGTKButton(EType Type = TYPE_STANDARD);
	virtual ~FGTKButton() { }

	void			OnCreate(FGTKSystem* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			SetText(const FString& Text)	{ m_Text = Text; }
	void			SetDown(bool bDown)				{ m_bDown = bDown; }
	EType			GetType()				const	{ return m_Type; }
	const FString&	GetText()				const	{ return m_Text; }

	CSignalClick	Signal_OnClick;

protected:
	void			CreateLook();

	bool			OnMouseClick(const CMouse&, int);
	bool			OnMouseRelease(const CMouse&, int);
	void			OnMouseEnter(const CMouse&);
	void			OnMouseLeave(const CMouse&);

protected:
	bool			m_bDown;
	EType			m_Type;
	FString			m_Text;

	FGTKSkinPart	m_SkinPart_ButtonUp;
	FGTKSkinPart	m_SkinPart_ButtonDown;
};

#endif
