// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_ELEMENT
#define FRAMEWORK_GTK_ELEMENT

#include <framework/base/class.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/smartptr.h>
#include <framework/base/registry.h>
#include <framework/input/inputkit.h>
#include "guievent.h"

class FCanvas;
class CGTK_Skin;
class CGTK_Element;
class CGTK_System;
class CGTK_DragAndDrop;

typedef FWeakPtr<CGTK_Element> CGTK_ElementWP;
typedef FSharedPtr<CGTK_Element> CGTK_ElementSP;
typedef FWeakPtr<CGTK_DragAndDrop> CDragAndDropWP;
typedef FSharedPtr<CGTK_DragAndDrop> CDragAndDropSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_DragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_DragAndDrop : public FClass
{
	F_CLASS_DECLARE(CGTK_DragAndDrop, FClass);

public:
	virtual void OnPaint(FCanvas *, const CGTK_Skin *, const ivec2 &Position) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_DragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_DragAndDropEvent : public CGTK_Event
{
public:
	CGTK_DragAndDropEvent(CGTK_ElementSP Source, CDragAndDropSP DragAndDrop) : CGTK_Event(Source), m_DragAndDrop(DragAndDrop) { }
	CDragAndDropSP m_DragAndDrop;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ElementLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ElementLook
{
public:
	virtual ~CGTK_ElementLook() { }
	virtual void Draw(FCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data = 0) pure;
	virtual ivec2 GetSize() const { return ivec2(0, 0); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_Element
// Description: GUI base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_Element : public FClass
{
	F_CLASS_DECLARE(CGTK_Element, FClass);

	friend class CGTK_System;
	
	typedef FArray<CGTK_ElementSP> CElementArray;
	typedef FSignal1<CGTK_FocusEvent> LSignalFocus;
	typedef FSignal1<CGTK_DragAndDropEvent> LSignalDragAndDrop;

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
	CGTK_Element();
	virtual ~CGTK_Element();

	virtual void			Initialize()														{ }
	virtual void			SetProperties(const FRegistry<> &);
	virtual void			OnPaint(FCanvas* pCanvas);
	virtual void			OnPainHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition = ivec2(0,0));

	virtual void			SetSize(const ivec2 &Size);
	virtual void			SetMargin(const ivec2 &Margin)										{ m_Margin = Margin; }
	virtual void			SetPosition(const ivec2 &Position)									{ m_Position = Position; }
	virtual ivec2			GetSize()													const	{ return m_Size; }
	virtual ivec2			GetMargin()													const	{ return m_Margin; }
	virtual ivec2			GetInnerSize()												const	{ return m_Size - 2*m_Margin; }
	virtual int				GetDrawBuffer()												const	{ return -1; }
	virtual bool			IsPointInside(const ivec2 &p)								const;

	virtual void			OnKeyEvent(const FInputDevice::LEvent &)								{ }
	virtual void 			OnMouseEnter(const CMouse &)										{ }
	virtual void 			OnMouseLeave(const CMouse &)										{ }
	virtual bool			OnMouseClick(const CMouse &, int Button)							{ return false; }
	virtual bool			OnMouseDblClick(const CMouse &Mouse, int Button)					{ return OnMouseClick(Mouse, Button); }
	virtual bool			OnMouseRelease(const CMouse &, int Button)							{ return false; }
	virtual bool 			OnMouseMove(const CMouse &)											{ return false; }
	virtual bool 			OnMouseWheel(const ivec2 &MousePosition, int Delta)					{ return false; }
	virtual bool			OnDragAndDrop(const CDragAndDropSP &)								{ return false; }
	virtual void			OnStyleChanged(int Style, bool bOn);
	virtual void			OnGotFocus();
	virtual void			OnLostFocus();
	virtual void			OnHide();
	virtual void			OnShow();

	virtual void			AddElement(const CGTK_ElementSP &Element, int iTab = -1);
	virtual void			RemoveElement(const CGTK_ElementSP &);
	virtual void			RemoveAllElements();
	virtual bool			IsTopElement() const;

	void					SetId(const FString &Id)											{ m_Id = Id; }
	void					SetLook(CGTK_ElementLook *pLook)									{ m_pLook = pLook; }
	void					SetSizeX(const int x)												{ SetSize(ivec2(x, m_Size.y)); }
	void					SetSizeY(const int y)												{ SetSize(ivec2(m_Size.x, y)); }
	void					SetPositionX(const int x)											{ SetPosition(ivec2(x, m_Position.y)); }
	void					SetPositionY(const int y)											{ SetPosition(ivec2(m_Position.x, y)); }
	void					SetPercentualSize(const ivec2 &s)									{ m_PercentualSize = s; }
	void					SetPercentualPosition(const ivec2 &p)								{ m_PercentualPosition = p; }
	void					SetUserData(int64 UserData)											{ m_UserData = UserData; }
	void					SetGuiSystem(CGTK_System *pGUI);

	void					AddStyle(int Style);
	void					RemoveStyle(int Style);
	bool					HasStyle(int Style)											const	{ return (m_Styles & Style) != 0;}

	const FString&			GetId()														const	{ return m_Id; }
	const CGTK_ElementWP&	GetParent()													const	{ return m_Parent; }
	CGTK_ElementLook*		GetLook()															{ return m_pLook; }
	CGTK_System*			GetSystem()															{ return m_pSystem; }
	CElementArray&			GetElements()														{ return m_Elements; }
	int64					GetUserData()														{ return m_UserData; }
	const int64				GetUserData()												const	{ return m_UserData; }
	class FFont*			GetDefaultFont();
	int						GetDefaultFontSize()										const;

	const ivec2&			GetRelativePosition()										const	{ return m_Position; }
	ivec2					GetAbsolutePosition()										const;
	ivec2					GetAbsolutePosition(const ivec2 &RelativePosition)			const;
	ivec2					GetRelativePosition(const ivec2 &AbsolutePosition)			const;

	bool					IsHot()														const;
	bool					IsVisible()													const;
	bool					HasFocus()													const;

	template <typename T>
	FSharedPtr<T>			FindElement(const FString &Id);

	LSignalFocus			Signal_OnFocusChanged;
	LSignalDragAndDrop		Signal_OnDragAndDrop;

private:
	CGTK_ElementSP			GetFocusedElement(const ivec2 &, ivec2 = ivec2(0,0));

protected:
	uint32					m_Styles;
	int64					m_UserData;

	ivec2					m_Size;
	ivec2					m_Margin;
	ivec2					m_Position;
	ivec2					m_PercentualSize;
	ivec2					m_PercentualPosition;

	FString					m_Id;

	CGTK_ElementWP			m_Parent;
	CElementArray			m_Elements;

	CGTK_Skin*				m_pSkin;
	CGTK_ElementLook*		m_pLook;
	CGTK_System*			m_pSystem;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ElementContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ElementContainer : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_ElementContainer, CGTK_Element);

public:
	bool IsPointInside(const ivec2 &p) const;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
FSharedPtr<T> CGTK_Element::FindElement(const FString &Id)
{
	for (int i = 0; i < m_Elements.GetSize(); i++)
	{
		if (m_Elements[i]->GetId() == Id && FClass::RTC_IsClass<T>(m_Elements[i]))
			return m_Elements[i];

		FSharedPtr<T> Element = m_Elements[i]->FindElement<T>(Id);

		if (Element.IsValidPtr())
			return Element;
	}

	return FSharedPtr<T>();
}

#endif
