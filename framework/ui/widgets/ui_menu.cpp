// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/layouts/ui_filllayout.h>
#include <framework/ui/widgets/ui_checkbox.h>
#include <framework/ui/widgets/ui_window.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_menu.h"

const FStringHash MenuBarItemClickEvent = "FMenuBarItem:OnClick";
const FStringHash MenuBarItemHoverEvent = "FMenuBarItem:OnHover";

F_CLASS_REGISTER(FMenuBar);
F_CLASS_REGISTER(FMenuBarItem);
F_CLASS_REGISTER(FMenuItemButton);
F_CLASS_REGISTER(FMenuItemCheckBox);
F_CLASS_REGISTER(FMenuItemSeparator);

// ----------------------------------------------------------------
// Class:		FMenu
// Description: N/A
// ----------------------------------------------------------------
class FMenu : public FFillLayout
{
	F_CLASS_DECLARE(FMenu, FFillLayout);

public:
	FMenu() { }
	~FMenu() { Close(); }

	// Called when this widget changes focus state
	virtual void OnFocusChanged(const FArrangedWidget&, bool bHaveFocus);
	// Called when a child widget changes focus state
	virtual void OnChildFocusChanged(const FArrangedWidget& ArrangedWidget, const FArrangedWidget& ArrangedChild, bool bHaveFocus);

	// Open popup menu
	bool Open(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, bool bAnimate, const FSharedPtr<FMenuBarItem>& MenuBarItem = FSharedPtr<FMenuBarItem>());
	// Close popup menu
	bool Close();
	// Returns true if open
	bool IsOpen() const { return m_LayerLayout.Lock() != nullptr; }

private:
	FWeakPtr<FMenuBarItem> m_MenuBarItem;
	FWeakPtr<FLayerLayout> m_LayerLayout;
	FWeakPtr<FLayer> m_Layer;
};

F_CLASS_REGISTER(FMenu);

// ----------------------------------------------------------------
// Function:	OnFocusChanged
// Description: N/A
// ----------------------------------------------------------------
void FMenu::OnFocusChanged(const FArrangedWidget& ArrangedWidget, bool bHaveFocus)
{
	const FSharedPtr<FWidget> FocusedWidget = ArrangedWidget.GetUserInterface()->GetFocusedWidget();
	if (!ArrangedWidget.FindArrangedForm(FocusedWidget))
		Close();
}

// ----------------------------------------------------------------
// Function:	OnChildFocusChanged
// Description: N/A
// ----------------------------------------------------------------
void FMenu::OnChildFocusChanged(const FArrangedWidget& ArrangedWidget, const FArrangedWidget& ArrangedChild, bool bHaveFocus)
{
	const FSharedPtr<FWidget> FocusedWidget = ArrangedWidget.GetUserInterface()->GetFocusedWidget();
	if (!ArrangedWidget.FindArrangedForm(FocusedWidget))
		Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FMenu::Open(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, bool bAnimate, const FSharedPtr<FMenuBarItem>& MenuBarItem)
{
	Close();

	m_LayerLayout = LayerLayout;
	m_Layer = LayerLayout->AddLayer(GetThis(), AlignRelative, FLayer::LAYERSIZERULE_DESIRED, bAnimate ? FLayer::FLAG_ANIMATE : 0);

	if (MenuBarItem)
	{
		m_MenuBarItem = MenuBarItem;
		MenuBarItem->SetMenuOpen(true);
	}

	return true;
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
		F_VERIFY( LayerLayout->RemoveLayer(m_Layer.Lock()) );
		m_LayerLayout.Reset();
		m_Layer.Reset();

		FSharedPtr<FMenuBarItem> MenuBarItem = m_MenuBarItem.Lock();
		if (MenuBarItem)
		{
			MenuBarItem->SetMenuOpen(false);
			MenuBarItem.Reset();
		}

		return true;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMenuItem
// Description: N/A
// ----------------------------------------------------------------
FMenuItem::FMenuItem()
{
	m_bHovered = false;
	m_bChildHovered = false;
	m_HoveredStyleName = "FMENUITEM:HOVERED";
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItem::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	FString Text;
	Properties.GetValue("TEXT", Text);

	FString Style;
	if (Properties.GetValue("HOVEREDSTYLE", Style))
		m_HoveredStyleName = Style;

	FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
	Label->SetStyle("FMENUITEM.LABEL");
	Label->SetText(Text);

	FFlowLayoutHorizontal::AddChild(Label);

	GetFlagsRef().Add(FWidget::FLAG_UPDATE);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnUpdate
// Description: N/A
// ----------------------------------------------------------------
void FMenuItem::OnUpdate(const FArrangedWidget& ArrangedWidget, const FStepInfo& StepInfo)
{
	// TODO: Temp solution. This should ideally be event driven
	const FSharedPtr<FWidget> HoveredWidget = ArrangedWidget.GetUserInterface()->GetHoveredWidget();
	const bool bHovered = HoveredWidget.GetPtr() == GetThis().GetPtr();
	const bool bChildHovered = ArrangedWidget.FindArrangedForm(HoveredWidget) != nullptr;

	if (bHovered != m_bHovered && bChildHovered != m_bChildHovered)
	{
		m_bHovered = bHovered;
		m_bChildHovered = bChildHovered;
		ArrangedWidget.InvalidateRect();
	}
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FMenuItem::GetStyle(const FStyleSheet* pStyleSheet) const
{
	if (m_bHovered || m_bChildHovered)
		return m_CachedStyle.Get(pStyleSheet, m_HoveredStyleName);
	else
		return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	CloseMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItem::CloseMenu(const FArrangedWidget& ArrangedWidget)
{
	const FArrangedWidget* pArrangedMenu = ArrangedWidget.FindParent<FMenu>();
	F_ASSERT(pArrangedMenu != nullptr);

	FSharedPtr<FMenu> Menu = pArrangedMenu->GetWidget();
	return Menu->Close();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemButton::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Event = Properties.GetValue<FString>("EVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemButton::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	F_VERIFY( CloseMenu(ArrangedWidget) );

	ArrangedWidget.InvokeEvent(m_Event, nullptr);

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemCheckBox::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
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
bool FMenuItemCheckBox::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button)
{
	FSharedPtr<FWidget> CheckBox = GetChild(1);
	const FArrangedWidget* pArrangedCheckBox = ArrangedWidget.FindArrangedForm(CheckBox);
	F_ASSERT(pArrangedCheckBox != nullptr);

	return GetChild(1)->OnMouseClick(*pArrangedCheckBox, InputState, Button);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuItemSeparator::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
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
	m_bMenuOpen = false;

	m_HoveredStyleName = "FMENUBARITEM:HOVERED";
	m_ClickedStyleName = "FMENUBARITEM:OPEN";
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBarItem::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	FString Style;

	if (Properties.GetValue("HOVEREDSTYLE", Style))
		m_HoveredStyleName = Style;
	if (Properties.GetValue("CLICKEDSTYLE", Style))
		m_ClickedStyleName = Style;

	m_MenuLayout = Properties.GetValue<FString>("MENU");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseEnter
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::OnMouseEnter(const FArrangedWidget& ArrangedWidget, const FInputState&)
{
	FWidgetEvent* pEvent = new FWidgetEvent_Parameter<FStringHash>(m_MenuLayout);
	ArrangedWidget.InvokeEvent(MenuBarItemHoverEvent, pEvent);

	m_bHovered = true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description: N/A
// ----------------------------------------------------------------
void FMenuBarItem::OnMouseLeave(const FArrangedWidget&, const FInputState&)
{
	m_bHovered = false;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBarItem::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	if (Button == 0)
	{
		FWidgetEvent* pEvent = new FWidgetEvent_Parameter<FStringHash>(m_MenuLayout);
		ArrangedWidget.InvokeEvent(MenuBarItemClickEvent, pEvent);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FMenuBarItem::GetStyle(const FStyleSheet* pStyleSheet) const
{
	if (m_bMenuOpen)
		return m_CachedStyle.Get(pStyleSheet, m_ClickedStyleName);
	else if (m_bHovered)
		return m_CachedStyle.Get(pStyleSheet, m_HoveredStyleName);
	else
		return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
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
	const FSharedPtr<FWidgetEvent_Parameter<FStringHash>> EventParameter = Event;
	const FStringHash& MenuName = EventParameter->GetParameter();

	OpenMenu(pUI, Event->GetSource(), MenuName, true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnHoverMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBar::Event_OnHoverMenu(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_Menu && m_Menu->IsOpen())
	{
		const FSharedPtr<FWidgetEvent_Parameter<FStringHash>> EventParameter = Event;
		const FStringHash& MenuName = EventParameter->GetParameter();

		if (MenuName != m_Menu->GetName())
			OpenMenu(pUI, Event->GetSource(), MenuName, true);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OpenMenu
// Description: N/A
// ----------------------------------------------------------------
void FMenuBar::OpenMenu(FUserInterface* pUI, const FSharedPtr<FMenuBarItem>& MenuBarItem, const FStringHash& MenuName, bool bAnimate)
{
	// Close old menu first
	CloseMenu();

	const FArrangedWidget* pArrangedWidget = pUI->FindArrangedWidget(GetThis());
	const FArrangedWidget* pLayerArranged = pArrangedWidget->FindParent<FLayerLayout>();

	FSharedPtr<FLayerLayout> Layer = pLayerArranged->GetWidget();

	// Create and open menu
	m_Menu = FWidget::CreateFromLayout(pUI->GetLayout(MenuName));
	m_Menu->SetName(MenuName);
	m_Menu->Open(Layer, MenuBarItem, bAnimate, MenuBarItem);

	// Move focus to the menu
	pUI->SetFocusedWidget(m_Menu);
}

// ----------------------------------------------------------------
// Function:	CloseMenu
// Description: N/A
// ----------------------------------------------------------------
bool FMenuBar::CloseMenu()
{
	if (m_Menu)
	{
		const bool bClosed = m_Menu->Close();
		m_Menu.Reset();
		return bClosed;
	}

	return false;
}
