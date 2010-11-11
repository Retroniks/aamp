// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SYSTEM
#define FRAMEWORK_GTK_SYSTEM

#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guielement.h"
#include "guiskin.h"

class FCanvas;
class FStepInfo;
class FRenderDevice;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKRoot : public FGTKElement
{
public:
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKSystem
// Description: Graphical User Interface
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKSystem
{
	friend class FGTKElement;
	typedef FGTKSystem ThisClass;

public:
	enum EFlag
	{
		FLAG_SHOW_CURSOR		= 0x1,
	};

	FGTKSystem();
	~FGTKSystem();

	bool						Initialize(FRenderDevice*, const ivec2& GuiSize);
	void						InitializeElement(const FGTKElementSP& Element, const FRegistry<>& Properties = FRegistry<>());

	void						Enable();
	void						Disable();
	void						Update(const FStepInfo&);
	void						Paint(FCanvas* pCanvas);


	void						AddElement(const FGTKElementSP&);
	void						RemoveElement(const FGTKElementSP&);
	void						LockElement(const FGTKElementSP&);
	void						UnlockElement();
	bool						BringOnTop(const FGTKElementSP&, FGTKElement* = 0x0);

	void						SetFlag(int Flag)												{ m_Flags |= Flag; }
	void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

	void						SetSkin(FGTKSkin* pSkin)										{ m_pSkin = pSkin; }
	void						SetDragAndDrop(const CDragAndDropSP& d, const ivec2& Off)		{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
	void						SetMouseCursor(const FGTKSkinPart& Image)						{ m_SkinPart_MouseCursor = Image; }
	void						SetFocusElement(const FGTKElementSP& Element);

	const ivec2&				GetMousePosition()												{ return m_MousePosition; }
	const FGTKElementWP&		GetHotElement()											const	{ return m_HotElement; }
	const FGTKElementWP&		GetFocusElement()										const	{ return m_FocusElement; }
	const FGTKElementSP&		GetRoot()												const	{ return m_Root; }
	FGTKSkin*					GetSkin()														{ return m_pSkin; }
	bool						IsEnabled()												const	{ return m_bEnabled; }
	bool						IsDragAndDropping()										const	{ return m_DragAndDrop.IsValidPtr(); }

private:
	void						HandleMouseMove(const FGTKElementSP&);
	void						HandleMouseDown(const FGTKElementSP&, int Button);
	void						HandleMouseUp(const FGTKElementSP&, int Button);
	void						HandleMouseWheel(const FGTKElementSP&, int Value);
	void						OnResize(FRenderDevice*);

private:
	int							m_Flags;
	bool						m_bEnabled;
	fp32						m_DblClickTimer;
	fp32						m_DblClickSpeed;

	FGTKSkin*					m_pSkin;

	// Elements
	FGTKElementSP				m_Root;
	FGTKElementWP				m_LockedElement;
	FGTKElementWP				m_HotElement;
	FGTKElementWP				m_FocusElement;

	// Drag and drop
	CDragAndDropSP				m_DragAndDrop;
	ivec2						m_DragAndDropDrawOffset;

	// Mouse handling
	ivec2						m_MouseDelta;
	ivec2						m_MousePosition;
	FGTKSkinPart				m_SkinPart_MouseCursor;
	CMouse						m_MouseController;
	CKeyboard					m_KeyboardController;
};

#endif
