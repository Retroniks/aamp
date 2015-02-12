// ----------------------------------------------------------------
// File: ui_propertygrid.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/widgets/ui_label.h>
#include "ui_propertygrid.h"
#include "ui_propertywidgets.h"

const FStringKey F_TEMPLATE_KEY_KEY			= "Key";
const FStringKey F_TEMPLATE_KEY_VALUE		= "Value";
const FStringKey F_TEMPLATE_KEY_WIDGET		= "Widget";
const FStringKey F_TEMPLATE_KEY_HIDDEN		= "bHidden";
const FStringKey F_TEMPLATE_KEY_UNKNOWN		= "bUnknown";
const FStringKey F_TEMPLATE_KEY_READONLY	= "bReadOnly";
const FStringKey F_TEMPLATE_KEY_CONSTRAINT	= "Constraint";
const FStringKey F_TEMPLATE_KEY_DISPLAYNAME	= "DisplayName";

F_CLASS_REGISTER(FPropertyGrid);

//#define TEST_REMOVE_UNCHANGED

// ----------------------------------------------------------------
// Function:	GetDisplayNameFromKey
// Description: N/A
// ----------------------------------------------------------------
static FString GetDisplayNameFromKey(const FString& Key)
{
	const int nKeyLength = Key.GetLength();

	bool bWasUpper = true;
	FString DisplayName;
	DisplayName.Reserve(nKeyLength);

	for (int i = 0; i < nKeyLength; i++)
	{
		const bool bUpper = FStringTools::IsUpper(Key[i]);

		if (bUpper && !bWasUpper)
			DisplayName += ' ';

		DisplayName += Key[i];
		bWasUpper = bUpper;
	}

	return DisplayName;
}

// ----------------------------------------------------------------
// Function:	FPropertyGrid
// Description: N/A
// ----------------------------------------------------------------
FPropertyGrid::FPropertyGrid()
{
	m_TreeWidget = FClassFactory::Create<FTreeWidget>();
}

// ----------------------------------------------------------------
// Function:	~FPropertyGrid
// Description: N/A
// ----------------------------------------------------------------
FPropertyGrid::~FPropertyGrid()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyGrid::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_ChangeEvent = Properties.GetValue<FString>("CHANGEEVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_TreeWidget, rArrangedWidget.GetLayoutRect(pStyleSheet));
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::Clear()
{
	m_ChangedProperties.Clear();
	m_DefaultProperties.Clear();
	m_TreeWidget->Clear();
}

// ----------------------------------------------------------------
// Function:	SetTemplate
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::SetTemplate(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& ChangedProperties)
{
	m_TreeWidget->Clear();
	m_DefaultProperties.Clear();
	m_ChangedProperties = ChangedProperties;

	FPropertyTreeStringKey::LConstContainerIterator It = Template.GetContainerIterator();
	FSharedPtr<FTreeWidget> Parent = m_TreeWidget;

	while (It)
	{
		AddPropertyWidgetFromTemplate(**It, Parent);
		++It;
	}
}

// ----------------------------------------------------------------
// Function:	AddPropertyWidgetFromTemplate
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::AddPropertyWidgetFromTemplate(const FPropertyTreeStringKey& Template, FSharedPtr<FTreeWidget>& rParent)
{
	FString Key;
	FString DisplayName;
	FSharedPtr<FWidget> Widget;

	const bool bValid = Template.GetValue(F_TEMPLATE_KEY_KEY, Key);
	if (!bValid)
		return;

	if (Template.IsPropertyKeyUsed(F_TEMPLATE_KEY_VALUE))
	{
		// Property
		F_ASSERT(!m_DefaultProperties.IsPropertyKeyUsed(Key));

		// The display name (name shown in the UI) is either the set or we use the key name
		if (!Template.GetValue(F_TEMPLATE_KEY_DISPLAYNAME, DisplayName))
			DisplayName = GetDisplayNameFromKey(Key);

		// Get value property
		const FProperty& ValueProperty = Template.GetProperty(F_TEMPLATE_KEY_VALUE);

		// Read flags
		const bool bHidden = Template.GetValue(F_TEMPLATE_KEY_HIDDEN, false);
		const bool bUnknown = Template.GetValue(F_TEMPLATE_KEY_UNKNOWN, false);
		const bool bReadOnly = Template.GetValue(F_TEMPLATE_KEY_READONLY, false);

		// Add to default
		m_DefaultProperties.SetProperty(Key, ValueProperty);

		// If unknown we use template value
		if (bUnknown)
			m_ChangedProperties.RemoveProperty(Key);

#ifdef TEST_REMOVE_UNCHANGED
		// Remove from changed properties if value is equal
		if (m_ChangedProperties.IsPropertyKeyUsed(Key) && m_ChangedProperties.GetProperty(Key) == ValueProperty)
			m_ChangedProperties.RemoveProperty(Key);
#endif

		if (!bHidden)
		{
			FSharedPtr<FPropertyWidget> PropertyWidget;
			FString WidgetType;

			if (Template.GetValue(F_TEMPLATE_KEY_WIDGET, WidgetType))
			{
				// Using specified widget class
				PropertyWidget = FClassFactory::Create("FPropertyWidget" + WidgetType);
				F_ASSERT(PropertyWidget != nullptr);
			}
			else
			{
				// Using default widget class
				switch (ValueProperty.GetType())
				{
				case FProperty::T_BOOL:
					PropertyWidget = FClassFactory::Create<FPropertyWidgetCheckBox>();
					break;
				case FProperty::T_FLOAT32:
					PropertyWidget = FClassFactory::Create<FPropertyWidgetFloat>();
					break;
				default:
					PropertyWidget = FClassFactory::Create<FPropertyWidgetTextBox>();
					break;
				}
			}

			// Create constraint if any
			if (Template.IsPropertyKeyUsed(F_TEMPLATE_KEY_CONSTRAINT))
			{
				const FString ClassName = "FPropertyWidgetConstraint_" + Template.GetValue<FString>(F_TEMPLATE_KEY_CONSTRAINT);
				FSharedPtr<FPropertyWidgetConstraint> Constraint = FClassFactory::Create(ClassName);

				if (Constraint && Constraint->Construct(Template))
					PropertyWidget->SetConstraint(Constraint);
			}

			PropertyWidget->SetProperty(this, Key, DisplayName, ValueProperty.GetType(), bReadOnly, bUnknown);

			rParent->AddChild(PropertyWidget);
		}
	}
	else
	{
		// Category
		FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
		Label->SetText(Key);
		Label->SetStyle("FPROPERTYGRID.CATEGORY");

		FSharedPtr<FTreeWidget> ChildTree = FClassFactory::Create<FTreeWidget>();
		ChildTree->SetRootWidget(Label);
		ChildTree->SetExpanded(true, false);

		m_TreeWidget->AddChild(ChildTree);

		rParent = ChildTree;
	}
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const
{
	rChildren.Clear();
	rChildren.PushBack(m_TreeWidget);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FPropertyGrid::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return m_TreeWidget->CalculateDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::SetProperty(const FString& Key, const FProperty& Property)
{
	F_ASSERT2(Property.GetType() == GetProperty(Key).GetType(), "Type mismatch");

#ifdef TEST_REMOVE_UNCHANGED
	if (m_DefaultProperties.GetProperty(Key) == Property)
		m_ChangedProperties.RemoveProperty(Key);
	else
#endif
		m_ChangedProperties.SetProperty(Key, Property);

	m_ArrangedWidget->InvokeEvent(m_ChangeEvent, new FWidgetEvent_PropertyChanged(m_ChangedProperties, Key));
}

// ----------------------------------------------------------------
// Function:	ResetProperty
// Description: N/A
// ----------------------------------------------------------------
void FPropertyGrid::ResetProperty(const FString& Key)
{
	m_ChangedProperties.RemoveProperty(Key);

	m_ArrangedWidget->InvokeEvent(m_ChangeEvent, new FWidgetEvent_PropertyChanged(m_ChangedProperties, Key));
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description: N/A
// ----------------------------------------------------------------
const FProperty& FPropertyGrid::GetProperty(const FString& Key)
{
	if (m_ChangedProperties.IsPropertyKeyUsed(Key))
		return m_ChangedProperties.GetProperty(Key);

	F_ASSERT(m_DefaultProperties.IsPropertyKeyUsed(Key));
	return m_DefaultProperties.GetProperty(Key);
}

// ----------------------------------------------------------------
// Function:	IsPropertyChanged
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyGrid::IsPropertyChanged(const FString& Key) const
{
	return m_ChangedProperties.IsPropertyKeyUsed(Key);
}
