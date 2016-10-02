// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_checkbox.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include "ui_menu.h"

const FStringHash MenuBarItemClickEvent = "FMenuBarItem:OnClick";
const FStringHash MenuBarItemHoverEvent = "FMenuBarItem:OnHover";

F_CLASS_REGISTER(FMenu);
F_CLASS_REGISTER(FMenuBar);
F_CLASS_REGISTER(FMenuBarItem);
F_CLASS_REGISTER(FMenuItemButton);
F_CLASS_REGISTER(FMenuItemCheckBox);
F_CLASS_REGISTER(FMenuItemSeparator);

// ----------------------------------------------------------------
// Function:	FMenu
// Description: N/A
// ----------------------------------------------------------------
FMenu::FMenu()
{
	m_EventHandler.RegisterAll(FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnAny>(this));
}

// ----------------------------------------------------------------
// Function:	~FMenu
// Description: N/A
// ----------------------------------------------------------------
FMenu::~FMenu()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	OnFocusLost
// Description: N/A
// ----------------------------------------------------------------
void FMenu::OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget)
{
	LSuperClass::OnFocusLost(FocusedWidget);

	if (FocusedWidget && IsArranged() && !GetArranged().FindChild(FocusedWidget))
		Close();
}

// ----------------------------------------------------------------
// Function:	OnChildFocusLost
// Description: N/A
// ----------------------------------------------------------------
void FMenu::OnChildFocusLost(const FSharedPtr<FWidget>& FocusedWidget)
{
	LSuperClass::OnChildFocusLost(FocusedWidget);

	if (FocusedWidget && IsArranged() && !GetArranged().FindChild(FocusedWidget))
		Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
void FMenu::Open(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative)
{
	Close();

	m_LayerLayout = LayerLayout;
	m_Layer = LayerLayout->AddLayer(GetThis(), AlignRelative, FLayer::LAYERSIZERULE_DESIRED, FLayer::FLAG_ANIMATE);
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
bool FMenu::Close()
{
	FSharedPtr<FLayerLayout> LayerLayout = m_LayerLayout.Lock();
	if (LayerLayout && LayerLayout->IsLastLayer(m_Layer.Lock()))
	{
		F_VERIFY(LayerLayout->RemoveLayer(m_Layer.Lock()));
		m_LayerLayout.Reset();
		m_Layer.Reset();

		// Set focus to event receiver
		auto EventReceiver = m_EventReceiver.Lock();
		if (EventReceiver)
			GetUserInterface()->SetFocusedWidget(EventReceiver);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	IsOpen
// Description: N/A
// ----------------------------------------------------------------
bool FMenu::IsOpen() const
{
	return m_Layer.Lock() != nullptr;
}

// ----------------------------------------------------------------
// Function:	SetEventReceiver
// Description: N/A
// ----------------------------------------------------------------
void FMenu::SetEventReceiver(const FWeakPtr<FWidget>& EventReciever)
{
	m_EventReceiver = EventReciever;
}

// ----------------------------------------------------------------
// Function:	Event_OnAny
// Description: N/A
// ----------------------------------------------------------------
bool FMenu::Event_OnAny(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	auto EventReceiver = m_EventReceiver.Lock();
	if (EventReceiver)
	{
		GetUserInterface()->InvokeEvent(EventReceiver, Event);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FMenu> FMenu::New(FUserInterface* pUI, const FStringHash& MenuName)
{
	FSharedPtr<FMenu> Menu = FClassFactory::Create<FMenu>();
	Menu->SetChild(CreateFromLayout(pUI, pUI->GetLayout(MenuName)));
	return Menu;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMenuItem
// Description: N/A
// ----------------------------------------------------------------
FMenuItem::FMenuItem()
{
	m_bHovered = false;
	m_HoveredStyleName = "FMENUITEM:HOVERED";
}

// ----------------------------------------------------------------
// Function:	~FMenuItem
// Description: N/A
// ----------------------------------------------------------------
FMenuItem::~FMenuItem()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItem::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	FString Text;
	Properties.GetPropertyValue("TEXT", Text);

	FString Style;
	if (Properties.GetPropertyValue("HOVEREDSTYLE", Style))
		m_HoveredStyleName = Style;

	FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
	Label->SetStyle("FMENUITEM.LABEL");
	Label->SetText(Text);

	FFlowLayoutHorizontal::AddChild(Label);

	GetFlagsRef().Add(FWidget::FLAG_UPDATE);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItem::OnMouseMove(const FInputState&)
{
	if (!m_bHovered)
	{
		Repaint();
		m_bHovered = true;
	}
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description: N/A
// ----------------------------------------------------------------
void FMenuItem::OnMouseLeave(const FInputState&)
{
	Repaint();
	m_bHovered = false;
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FMenuItem::GetStyle(const FStyleSheet* pStyleSheet) const
{
	if (m_bHovered)
		return m_CachedStyle.Get(pStyleSheet, m_HoveredStyleName);
	else
		return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	CloseMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItem::CloseMenu()
{
	auto Menu = GetArranged().FindParent<FMenu>();
	return Menu->Close();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemButton::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	m_Event = Properties.GetPropertyValue<FString>("EVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemButton::OnMouseClick(const FInputState&, int Button)
{
	F_VERIFY(CloseMenu());

	InvokeEvent(m_Event, new FWidgetEvent);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemButton::OnMouseRelease(const FInputState&, int Button)
{
	F_VERIFY(CloseMenu());

	InvokeEvent(m_Event, new FWidgetEvent);

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemCheckBox::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	FSharedPtr<FCheckBox> CheckBox = FClassFactory::Create<FCheckBox>();
	CheckBox->SetStyle("FMENUITEMCHECKBOX.CHECKBOX");
	AddChild(CheckBox);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemCheckBox::OnMouseClick(const FInputState& InputState, int Button)
{
	return GetChild(1)->OnMouseClick(InputState, Button);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemSeparator::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FMenuItemSeparator::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	pStyleSheet->PaintBrush(pCanvas, "MENU.SEPARATOR", Rect);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FMenuItemSeparator::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return pStyleSheet->FindBrush("MENU.SEPARATOR").GetDimensions();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMenuBarItem
// Description: N/A
// ----------------------------------------------------------------
FMenuBarItem::FMenuBarItem()
{
	m_bHovered = false;

	m_HoveredStyleName = "FMENUBARITEM:HOVERED";
	m_ClickedStyleName = "FMENUBARITEM:OPEN";
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBarItem::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	FString Style;

	if (Properties.GetPropertyValue("HOVEREDSTYLE", Style))
		m_HoveredStyleName = Style;
	if (Properties.GetPropertyValue("CLICKEDSTYLE", Style))
		m_ClickedStyleName = Style;

	m_MenuLayout = Properties.GetPropertyValue<FString>("MENU");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseEnter
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::OnMouseEnter(const FInputState&)
{
	FWidgetEvent* pEvent = new FWidgetEvent_Parameter<FStringHash>(m_MenuLayout);
	InvokeEvent(MenuBarItemHoverEvent, pEvent);
	Repaint();

	m_bHovered = true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::OnMouseLeave(const FInputState&)
{
	Repaint();

	m_bHovered = false;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBarItem::OnMouseClick(const FInputState&, int Button)
{
	if (Button == 0)
	{
		FWidgetEvent* pEvent = new FWidgetEvent_Parameter<FStringHash>(m_MenuLayout);
		InvokeEvent(MenuBarItemClickEvent, pEvent);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FMenuBarItem::GetStyle(const FStyleSheet* pStyleSheet) const
{
	if (m_OpenMenu.Lock())
		return m_CachedStyle.Get(pStyleSheet, m_ClickedStyleName);
	else if (m_bHovered)
		return m_CachedStyle.Get(pStyleSheet, m_HoveredStyleName);
	else
		return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	OpenMenu
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::OpenMenu(FUserInterface* pUI)
{
	//F_ASSERT(m_OpenMenu == nullptr);

	FSharedPtr<FLayerLayout> Layer = FLayerLayout::FindParentLayerLayout(pUI, GetThis());

	// Open menu
	FSharedPtr<FMenu> Menu = FMenu::New(pUI, m_MenuLayout);
	Menu->Open(Layer, GetThis());

	// Save a weak reference to the menu
	m_OpenMenu = Menu;
}

// ----------------------------------------------------------------
// Function:	CloseMenu
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::CloseMenu()
{
	FSharedPtr<FMenu> Menu = m_OpenMenu.Lock();
	if (Menu)
		Menu->Close();

	m_OpenMenu.Reset();
}

// ----------------------------------------------------------------
// Function:	IsMenuOpen
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBarItem::IsMenuOpen() const
{
	FSharedPtr<FMenu> Menu = m_OpenMenu.Lock();
	if (Menu)
		return Menu->IsOpen();

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMenuBar
// Description: N/A
// ----------------------------------------------------------------
FMenuBar::FMenuBar()
{
	m_EventHandler.Register(MenuBarItemClickEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnClickMenu>(this));
	m_EventHandler.Register(MenuBarItemHoverEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnHoverMenu>(this));
}

// ----------------------------------------------------------------
// Function:	Event_OnClickMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBar::Event_OnClickMenu(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	OpenMenu(pUI, Event->GetSource());

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnHoverMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBar::Event_OnHoverMenu(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_MenuBarItem && m_MenuBarItem->IsMenuOpen() && m_MenuBarItem.GetPtr() != Event->GetSource().GetPtr())
		OpenMenu(pUI, Event->GetSource());

	return true;
}

// ----------------------------------------------------------------
// Function:	OpenMenu
// Description: N/A
// ----------------------------------------------------------------
void FMenuBar::OpenMenu(FUserInterface* pUI, const FSharedPtr<FMenuBarItem>& MenuBarItem)
{
	// Close old menu first
	CloseMenu();

	// Create and open menu
	m_MenuBarItem = MenuBarItem;
	MenuBarItem->OpenMenu(pUI);
}

// ----------------------------------------------------------------
// Function:	CloseMenu
// Description: N/A
// ----------------------------------------------------------------
void FMenuBar::CloseMenu()
{
	if (m_MenuBarItem)
	{
		m_MenuBarItem->CloseMenu();
		m_MenuBarItem.Reset();
	}
}
