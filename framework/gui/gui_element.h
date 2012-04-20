// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_element.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/hash.h>
#include <framework/base/class.h>
#include <framework/base/signal.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/rect.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/adt/propertytree.h>
#include <framework/input/inputdrv.h>
#include "gui_event.h"

class FCanvas;
class FGUISkin;
class FGUIElement;
class FGUIRoot;
class FGUIDragAndDrop;

typedef FWeakPtr<FGUIElement> FGUIElementWP;
typedef FSharedPtr<FGUIElement> FGUIElementSP;
typedef FWeakPtr<FGUIDragAndDrop> FDragAndDropWP;
typedef FSharedPtr<FGUIDragAndDrop> FDragAndDropSP;
typedef FRect<int> FGUIRect;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIMargin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIMargin
{
public:

private:
	FGUIRect m_Rect;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIDragAndDrop : public FClass
{
	F_CLASS_DECLARE(FGUIDragAndDrop, FClass);

public:
	virtual void OnPaint(FCanvas*, const FGUISkin*, const ivec2& Position) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIDragAndDropEvent : public FGUIEvent
{
public:
	FGUIDragAndDropEvent(FGUIElementSP Source, FDragAndDropSP DragAndDrop) : FGUIEvent(Source), m_DragAndDrop(DragAndDrop) { }
	FDragAndDropSP m_DragAndDrop;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIElementLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIElementLook
{
public:
	virtual ~FGUIElementLook() { }
	virtual void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data = 0) pure;
	virtual ivec2 GetSize() const { return ivec2(0, 0); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIElement
// Description: GUI base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIElement : public FClass
{
	F_CLASS_DECLARE(FGUIElement, FClass);

	friend class FGUIRoot;

	typedef FArray<FGUIElementSP> LElementArray;
	typedef FSignal1<FGUIFocusEvent> LSignalFocus;
	typedef FSignal1<FGUIDragAndDropEvent> LSignalDragAndDrop;

public:
	enum LStyle
	{
		STYLE_ALWAYS_ON_TOP		= F_BIT(0),
		STYLE_ALWAYS_ON_BOTTOM	= F_BIT(1),
		STYLE_ANCHOR_TOP		= F_BIT(2),
		STYLE_ANCHOR_LEFT		= F_BIT(3),
		STYLE_ANCHOR_RIGHT		= F_BIT(4),
		STYLE_ANCHOR_BOTTOM		= F_BIT(5),
		STYLE_VISIBLE			= F_BIT(6),
		STYLE_NO_DRAW			= F_BIT(7),
		STYLE_NO_DRAW_CHILDREN	= F_BIT(8),
		STYLE_CLIP				= F_BIT(9),
		STYLE_TEXT_BOLD			= F_BIT(10),
		STYLE_EXTENDED_BIT		= 16,
	};

public:
	FGUIElement();
	virtual ~FGUIElement();

	virtual void OnCreate(FGUIRoot* pRoot);
	virtual void OnProperties(const FPropertyTreeHashKey&);
	virtual void OnPaint(FCanvas* pCanvas);
	virtual void OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition = ivec2(0,0));
	virtual void OnUpdate(const FStepInfo&) { }

	virtual void SetSize(const ivec2& Size);
	virtual void SetPadding(const ivec2& Padding)		{ m_Padding = Padding; }
	virtual void SetPosition(const ivec2& Position)		{ m_Position = Position; }
	virtual ivec2 GetSize() const						{ return m_Size; }
	virtual ivec2 GetMargin() const						{ return m_Padding; }
	virtual ivec2 GetInnerSize() const					{ return m_Size - 2*m_Padding; }
	virtual bool IsPointInside(const ivec2& p) const;

	virtual void OnKeyboardType(const FInputState&, const FInputEvent&, const FString&)					{ }
	virtual void OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	virtual void OnMouseEnter(const FInputState&)							{ }
	virtual void OnMouseLeave(const FInputState&)							{ }
	virtual bool OnMouseClick(const FInputState&, int Button)				{ return false; }
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button)	{ return OnMouseClick(InputState, Button); }
	virtual bool OnMouseRelease(const FInputState&, int Button)				{ return false; }
	virtual bool OnMouseMove(const FInputState&)							{ return false; }
	virtual bool OnMouseWheel(const FInputState&, int Delta)				{ return false; }
	virtual bool OnDragAndDrop(const FDragAndDropSP&)						{ return false; }
	virtual void OnStyleChanged(int Style, bool bOn);
	virtual void OnFocusGained();
	virtual void OnFocusLost();
	virtual void OnHide();
	virtual void OnShow();

	virtual void AddChild(const FGUIElementSP& Element, int iTab = -1);
	virtual void RemoveChild(const FGUIElementSP&);
	virtual void RemoveChildren();
	virtual bool IsTopElement() const;

	void SetIdentifier(uint32 Identifier)		{ m_Identifier = Identifier; }
	void SetLook(FGUIElementLook* pLook)		{ m_pLook = pLook; }
	void SetSizeX(const int x)					{ SetSize(ivec2(x, m_Size.y)); }
	void SetSizeY(const int y)					{ SetSize(ivec2(m_Size.x, y)); }
	void SetPositionX(const int x)				{ SetPosition(ivec2(x, m_Position.y)); }
	void SetPositionY(const int y)				{ SetPosition(ivec2(m_Position.x, y)); }
	void SetPercentualSize(const ivec2& s)		{ m_PercentualSize = s; }
	void SetPercentualPosition(const ivec2& p)	{ m_PercentualPosition = p; }
	void SetUserData(int64 UserData)			{ m_UserData = UserData; }
	void SetUserData2(FClassWP UserData2)		{ m_UserData2 = UserData2; }

	void AddStyle(int Style);
	void RemoveStyle(int Style);
	bool HasStyle(int Style) const				{ return (m_Styles & Style) != 0;}

	FGUIRoot* GetRoot()							{ return m_pRoot; }
	LElementArray& GetChildren()				{ return m_Children; }
	FGUIElementLook* GetLook()					{ return m_pLook; }
	const FGUIElementWP& GetParent() const		{ return m_Parent; }

	uint32 GetIdentifier() const				{ return m_Identifier; }
	const int64 GetUserData() const				{ return m_UserData; }
	const FClassWP GetUserData2() const			{ return m_UserData2; }
	
	int GetDefaultFontSize() const;
	class FFont* GetDefaultFont();

	bool IsHot() const;
	bool IsVisible() const;
	bool HasFocus() const;

	const ivec2& GetPadding() const	{ return m_Padding; }
	const ivec2& GetRelativePosition() const	{ return m_Position; }

	ivec2 GetAbsolutePosition() const;
	ivec2 GetAbsolutePosition(const ivec2& RelativePosition) const;
	ivec2 GetRelativePosition(const ivec2& AbsolutePosition) const;

	FGUIRect GetRect() const;
	FGUIRect GetRectAbsolute() const;
	FGUIRect GetContentRect() const;
	FGUIRect GetContentRectAbsolute() const;

	template <typename T> FSharedPtr<T> FindChild(uint32 Identifier) const;
	template <typename T> FSharedPtr<T> FindChild(const FString& Identifier) const { return FindChild<T>(FHash32(Identifier)); }

	LSignalFocus m_Signal_OnFocusChanged;
	LSignalDragAndDrop m_Signal_OnDragAndDrop;

protected:
	FGUIElementSP GetElementFromPosition(const ivec2&, ivec2 = ivec2(0,0));

	FGUIRoot* m_pRoot;
	FGUISkin* m_pSkin;
	FGUIElementLook* m_pLook;

	uint32 m_Styles;
	uint32 m_Identifier;

	int64 m_UserData;
	FClassWP m_UserData2;

	FGUIElementWP m_Parent;
	LElementArray m_Children;

//private:
	ivec2 m_Size;
	ivec2 m_Padding;
	ivec2 m_Position;
	ivec2 m_PercentualSize;
	ivec2 m_PercentualPosition;

	// The rect of this widget relative to the parent rect
	FGUIRect m_Rect;
	//// The space around the widget
	FGUIMargin m_Margin;
	//// The space around the content inside the widget
	//FGUIMargin m_Padding;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIElementContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIElementContainer : public FGUIElement
{
	F_CLASS_DECLARE(FGUIElementContainer, FGUIElement);

public:
	bool IsPointInside(const ivec2& p) const;
	void OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
FSharedPtr<T> FGUIElement::FindChild(uint32 Identifier) const
{
	for (int i = 0; i < m_Children.GetLength(); i++)
	{
		if (m_Children[i]->GetIdentifier() == Identifier && m_Children[i]->IsClass<T>())
			return m_Children[i];

		FSharedPtr<T> Element = m_Children[i]->FindChild<T>(Identifier);

		if (Element)
			return Element;
	}

	return FSharedPtr<T>();
}
