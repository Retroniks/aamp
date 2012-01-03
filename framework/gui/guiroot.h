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
class FRenderDriver;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKRoot
// Description: Graphical User Interface
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKRoot : public FGTKElement
{
	friend class FGTKElement;
	typedef FGTKRoot LThisClass;

public:
	enum EFlag
	{
		FLAG_SHOW_CURSOR = 0x1,
	};

	FGTKRoot();
	~FGTKRoot();

	bool Initialize(FRenderDriver*, const ivec2& GuiSize);
	void InitializeElement(const FGTKElementSP& Element, const FRegistry<>& Properties = FRegistry<>());

	void Update(const FStepInfo&);
	void Paint(FCanvas* pCanvas);

	void Enable();
	void Disable();

	void StartTextInput();
	void StopTextInput();

	void LockChild(const FGTKElementSP&);
	void UnlockChild();

	bool BringOnTop(const FGTKElementSP&, FGTKElement* = 0x0);

	void AddFlag(int Flag)												{ m_Flags |= Flag; }
	void RemoveFlag(int Flag)											{ m_Flags &= ~Flag; }

	void SetSkin(FGTKSkin* pSkin)										{ m_pSkin = pSkin; }
	void SetDragAndDrop(const CDragAndDropSP& d, const ivec2& Off)		{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
	void SetMouseCursor(const FGTKSkinPart& Image)						{ m_SkinPart_MouseCursor = Image; }
	void SetFocusElement(const FGTKElementSP& Element);

	ivec2 GetMousePosition()												{ return m_InputState->GetMousePosition(); }
	const FGTKElementWP& GetHotElement()											const	{ return m_HotElement; }
	const FGTKElementWP& GetFocusElement()										const	{ return m_FocusElement; }
	FGTKSkin* GetSkin()														{ return m_pSkin; }
	bool IsEnabled()												const	{ return m_bEnabled; }
	bool IsDragAndDropping()										const	{ return m_DragAndDrop != 0x0; }

private:
	void HandleMouseMove(const FGTKElementSP&);
	void HandleMouseDown(const FGTKElementSP&, int Button);
	void HandleMouseUp(const FGTKElementSP&, int Button);
	void HandleMouseWheel(const FGTKElementSP&, int Value);
	
	void OnDisplayResize(FRenderDriver*);

private:
	int32 m_Flags;
	bool m_bEnabled;
	fp32 m_DblClickTimer;
	fp32 m_DblClickSpeed;

	FGTKSkin* m_pSkin;

	// Elements
	FGTKElementWP m_HotElement;
	FGTKElementWP m_FocusElement;
	FGTKElementWP m_LockedElement;

	// Drag and drop
	CDragAndDropSP m_DragAndDrop;
	ivec2 m_DragAndDropDrawOffset;

	// Mouse handling
	FGTKSkinPart m_SkinPart_MouseCursor;
	FSharedPtr<FInputState> m_InputState;
};
