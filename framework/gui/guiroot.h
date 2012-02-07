// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiroot.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/input/inputdrv.h>
#include "guielement.h"
#include "guiskin.h"

class FCanvas;
class FStepInfo;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIRoot
// Description: Graphical User Interface
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIRoot : public FGUIElement
{
	friend class FGUIElement;
	typedef FGUIRoot LThisClass;

public:
	enum EFlag
	{
		FLAG_SHOW_CURSOR = 0x1,
	};

	FGUIRoot();
	~FGUIRoot();

	bool Initialize(const ivec2& GuiSize);
	void InitializeElement(const FGUIElementSP& Element, const FPropertyTree<>& Properties = FPropertyTree<>());

	void Paint(FCanvas* pCanvas);
	void Update(const FStepInfo&, const FInputState&);
	void HandleInputEvent(const FInputState&, const FInputEvent&);

	void Enable();
	void Disable();

	void StartTextInput();
	void StopTextInput();

	void LockChild(const FGUIElementSP&);
	void UnlockChild();

	bool BringOnTop(const FGUIElementSP&, FGUIElement* = 0x0);

	void AddFlag(int Flag)												{ m_Flags |= Flag; }
	void RemoveFlag(int Flag)											{ m_Flags &= ~Flag; }

	void SetSkin(FGUISkin* pSkin)										{ m_pSkin = pSkin; }
	void SetDragAndDrop(const CDragAndDropSP& d, const ivec2& Off)		{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
	void SetMouseCursor(const FGUISkinPart& Image)						{ m_SkinPart_MouseCursor = Image; }
	void SetFocusElement(const FGUIElementSP& Element);

	const FGUIElementWP& GetHotElement()							const	{ return m_HotElement; }
	const FGUIElementWP& GetFocusElement()							const	{ return m_FocusElement; }
	FGUISkin* GetSkin()														{ return m_pSkin; }
	bool IsEnabled()												const	{ return m_bEnabled; }
	bool IsDragAndDropping()										const	{ return m_DragAndDrop != 0x0; }

private:
	void HandleMouseMove(const FInputState&, const FGUIElementSP&);
	void HandleMouseDown(const FInputState&, const FGUIElementSP&, int Button);
	void HandleMouseUp(const FInputState&, const FGUIElementSP&, int Button);
	void HandleMouseWheel(const FInputState&, const FGUIElementSP&, int Value);
	
	void OnDisplayResize(FRenderDriver*);

private:
	int32 m_Flags;
	bool m_bEnabled;
	fp32 m_DblClickTimer;
	fp32 m_DblClickSpeed;

	FGUISkin* m_pSkin;

	ivec2 m_MousePosition;

	// Elements
	FGUIElementWP m_HotElement;
	FGUIElementWP m_FocusElement;
	FGUIElementWP m_LockedElement;

	// Drag and drop
	CDragAndDropSP m_DragAndDrop;
	ivec2 m_DragAndDropDrawOffset;

	// Mouse handling
	FGUISkinPart m_SkinPart_MouseCursor;
	//FSharedPtr<FInputState> m_InputState;
};
