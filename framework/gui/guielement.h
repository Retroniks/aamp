// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/hash.h>
#include <framework/base/class.h>
#include <framework/base/signal.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/adt/propertytree.h>
#include <framework/input/inputdrv.h>
#include "guievent.h"

class FCanvas;
class FGTKSkin;
class FGTKElement;
class FGTKRoot;
class FGTKDragAndDrop;

typedef FWeakPtr<FGTKElement> FGTKElementWP;
typedef FSharedPtr<FGTKElement> FGTKElementSP;
typedef FWeakPtr<FGTKDragAndDrop> CDragAndDropWP;
typedef FSharedPtr<FGTKDragAndDrop> CDragAndDropSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKDragAndDrop : public FClass
{
	F_CLASS_DECLARE(FGTKDragAndDrop, FClass);

public:
	virtual void OnPaint(FCanvas*, const FGTKSkin*, const ivec2& Position) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKDragAndDropEvent : public FGTKEvent
{
public:
	FGTKDragAndDropEvent(FGTKElementSP Source, CDragAndDropSP DragAndDrop) : FGTKEvent(Source), m_DragAndDrop(DragAndDrop) { }
	CDragAndDropSP m_DragAndDrop;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKElementLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKElementLook
{
public:
	virtual ~FGTKElementLook() { }
	virtual void OnPaint(FCanvas*, FGTKSkin*, FGTKElement*, uint32 Data = 0) pure;
	virtual ivec2 GetSize() const { return ivec2(0, 0); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKElement
// Description: GUI base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKElement : public FClass
{
	F_CLASS_DECLARE(FGTKElement, FClass);

	friend class FGTKRoot;

	typedef FArray<FGTKElementSP> LElementArray;
	typedef FSignal1<FGTKFocusEvent> LSignalFocus;
	typedef FSignal1<FGTKDragAndDropEvent> LSignalDragAndDrop;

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
	FGTKElement();
	virtual ~FGTKElement();

	virtual void			OnCreate(FGTKRoot* pRoot);
	virtual void			OnProperties(const FPropertyTree<>&);
	virtual void			OnPaint(FCanvas* pCanvas);
	virtual void			OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition = ivec2(0,0));
	virtual void			OnUpdate(const FStepInfo&) { }

	virtual void			SetSize(const ivec2& Size);
	virtual void			SetMargin(const ivec2& Margin)										{ m_Margin = Margin; }
	virtual void			SetPosition(const ivec2& Position)									{ m_Position = Position; }
	virtual ivec2			GetSize()													const	{ return m_Size; }
	virtual ivec2			GetMargin()													const	{ return m_Margin; }
	virtual ivec2			GetInnerSize()												const	{ return m_Size - 2*m_Margin; }
	virtual bool			IsPointInside(const ivec2& p)								const;

	virtual void			OnKeyboardType(const FInputState&, const FInputEvent&, const FString&)					{ }
	virtual void			OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	virtual void 			OnMouseEnter(const FInputState&)									{ }
	virtual void 			OnMouseLeave(const FInputState&)									{ }
	virtual bool			OnMouseClick(const FInputState&, int Button)						{ return false; }
	virtual bool			OnMouseDblClick(const FInputState& InputState, int Button)			{ return OnMouseClick(InputState, Button); }
	virtual bool			OnMouseRelease(const FInputState&, int Button)						{ return false; }
	virtual bool 			OnMouseMove(const FInputState&)										{ return false; }
	virtual bool 			OnMouseWheel(const FInputState&, int Delta)							{ return false; }
	virtual bool			OnDragAndDrop(const CDragAndDropSP&)								{ return false; }
	virtual void			OnStyleChanged(int Style, bool bOn);
	virtual void			OnFocusGained();
	virtual void			OnFocusLost();
	virtual void			OnHide();
	virtual void			OnShow();

	virtual void			AddChild(const FGTKElementSP& Element, int iTab = -1);
	virtual void			RemoveChild(const FGTKElementSP&);
	virtual void			RemoveChildren();
	virtual bool			IsTopElement() const;

	void					SetIdentifier(uint32 Identifier)									{ m_Identifier = Identifier; }
	void					SetLook(FGTKElementLook* pLook)										{ m_pLook = pLook; }
	void					SetSizeX(const int x)												{ SetSize(ivec2(x, m_Size.y)); }
	void					SetSizeY(const int y)												{ SetSize(ivec2(m_Size.x, y)); }
	void					SetPositionX(const int x)											{ SetPosition(ivec2(x, m_Position.y)); }
	void					SetPositionY(const int y)											{ SetPosition(ivec2(m_Position.x, y)); }
	void					SetPercentualSize(const ivec2& s)									{ m_PercentualSize = s; }
	void					SetPercentualPosition(const ivec2& p)								{ m_PercentualPosition = p; }
	void					SetUserData(int64 UserData)											{ m_UserData = UserData; }
	void					SetUserData2(FClassWP UserData2)									{ m_UserData2 = UserData2; }

	void					AddStyle(int Style);
	void					RemoveStyle(int Style);
	bool					HasStyle(int Style)											const	{ return (m_Styles & Style) != 0;}

	uint32					GetIdentifier()												const	{ return m_Identifier; }
	const FGTKElementWP&	GetParent()													const	{ return m_Parent; }
	FGTKElementLook*		GetLook()															{ return m_pLook; }
	FGTKRoot*				GetRoot()															{ return m_pRoot; }
	LElementArray&			GetChildren()														{ return m_Children; }
	int64					GetUserData()														{ return m_UserData; }
	const int64				GetUserData()												const	{ return m_UserData; }
	const FClassWP			GetUserData2()												const	{ return m_UserData2; }
	class FFont*			GetDefaultFont();
	int						GetDefaultFontSize()										const;

	const ivec2&			GetRelativePosition()										const	{ return m_Position; }
	ivec2					GetAbsolutePosition()										const;
	ivec2					GetAbsolutePosition(const ivec2& RelativePosition)			const;
	ivec2					GetRelativePosition(const ivec2& AbsolutePosition)			const;

	bool					IsHot()														const;
	bool					IsVisible()													const;
	bool					HasFocus()													const;

	template <typename T> FSharedPtr<T> FindChild(uint32 Identifier) const;
	template <typename T> FSharedPtr<T> FindChild(const FString& Identifier) const { return FindChild<T>(FHash32(Identifier)); }

	LSignalFocus			m_Signal_OnFocusChanged;
	LSignalDragAndDrop		m_Signal_OnDragAndDrop;

private:
	FGTKElementSP			GetElementFromPosition(const ivec2&, ivec2 = ivec2(0,0));

protected:
	uint32					m_Styles;

	int64					m_UserData;
	FClassWP				m_UserData2;

	ivec2					m_Size;
	ivec2					m_Margin;
	ivec2					m_Position;
	ivec2					m_PercentualSize;
	ivec2					m_PercentualPosition;

	uint32					m_Identifier;

	FGTKElementWP			m_Parent;
	LElementArray			m_Children;

	FGTKSkin*				m_pSkin;
	FGTKElementLook*		m_pLook;
	FGTKRoot*				m_pRoot;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKElementContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKElementContainer : public FGTKElement
{
	F_CLASS_DECLARE(FGTKElementContainer, FGTKElement);

public:
	bool IsPointInside(const ivec2& p) const;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
FSharedPtr<T> FGTKElement::FindChild(uint32 Identifier) const
{
	for (int i = 0; i < m_Children.GetSize(); i++)
	{
		if (m_Children[i]->GetIdentifier() == Identifier && FClass::RTC_IsClass<T>(m_Children[i]))
			return m_Children[i];

		FSharedPtr<T> Element = m_Children[i]->FindChild<T>(Identifier);

		if (Element)
			return Element;
	}

	return FSharedPtr<T>();
}
