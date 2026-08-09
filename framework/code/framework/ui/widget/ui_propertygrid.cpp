// ----------------------------------------------------------------
// File: ui_propertygrid.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/widget/ui_label.h>
#include "ui_propertygrid.h"
#include "ui_propertywidgets.h"

const FStringKeyUpper F_TEMPLATE_KEY_KEY = "Key";
const FStringKeyUpper F_TEMPLATE_KEY_VALUE = "Value";
const FStringKeyUpper F_TEMPLATE_KEY_NAME = "Name";
const FStringKeyUpper F_TEMPLATE_KEY_EVENT = "Event";
const FStringKeyUpper F_TEMPLATE_KEY_WIDGET = "Widget";
const FStringKeyUpper F_TEMPLATE_KEY_WIDGET_TYPE = "Type";
const FStringKeyUpper F_TEMPLATE_KEY_HIDDEN = "bHidden";
const FStringKeyUpper F_TEMPLATE_KEY_UNKNOWN = "bUnknown";
const FStringKeyUpper F_TEMPLATE_KEY_READONLY = "bReadOnly";
const FStringKeyUpper F_TEMPLATE_KEY_DISPLAYNAME = "DisplayName";
const FStringKeyUpper F_TEMPLATE_KEY_UNIT = "Unit";
const FStringKeyUpper F_TEMPLATE_KEY_CONSTRAINT = "Constraint";
const FStringKeyUpper F_TEMPLATE_KEY_CONSTRAINT_TYPE = "Type";

F_CLASS_REGISTER(FPropertyGrid);

//#define TEST_REMOVE_UNCHANGED

// ----------------------------------------------------------------
// Function:	GetDisplayNameFromKey
// Description:	N/A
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
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::Construct()
{
	LSuperClass::Construct();

	m_TreeWidget = New<FTreeWidget>();
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyGrid::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_ChangeEvent = Properties.ReturnPropertyValue<FString>("CHANGEEVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_TreeWidget, m_Arranged.GetLayoutRect(pStyleSheet));
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::Clear()
{
	m_ChangedProperties.Clear();
	m_DefaultProperties.Clear();
	m_PropertyEvents.Clear();
	m_TreeWidget->Clear();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::Create(const FPropertyMapStringKey& Template, const FPropertyMapStringKey& ChangedProperties)
{
	m_TreeWidget->Clear();
	m_DefaultProperties.Clear();
	m_ChangedProperties = ChangedProperties;

	FSharedPtr<FTreeWidget> Parent = m_TreeWidget;

	for (auto It = Template.GetIterator(); It.IsValid(); ++It)
	{
		if (It->IsMap())
			AddPropertyWidgetFromTemplate(It->GetMap(), Parent);
	}
}

// ----------------------------------------------------------------
// Function:	AddPropertyWidgetFromTemplate
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::AddPropertyWidgetFromTemplate(const FPropertyMapStringKey& Template, FSharedPtr<FTreeWidget>& rParent)
{
	FString Key;
	FString DisplayName;
	FSharedPtr<FWidget> Widget;

	const bool bValid = Template.GetPropertyValue(F_TEMPLATE_KEY_KEY, Key);
	if (!bValid)
		return;

	// Store per-property event if defined
	FString PropertyEvent;
	if (Template.GetPropertyValue(F_TEMPLATE_KEY_EVENT, PropertyEvent))
		m_PropertyEvents[Key] = FStringHash(PropertyEvent);

	if (Template.IsProperty(F_TEMPLATE_KEY_VALUE))
	{
		// Property
		F_ASSERT(!m_DefaultProperties.IsKeyUsed(Key));

		// The display name (name shown in the UI) is either the set or we use the key name
		if (!Template.GetPropertyValue(F_TEMPLATE_KEY_DISPLAYNAME, DisplayName))
			DisplayName = GetDisplayNameFromKey(Key);

		// Get value property
		const FProperty& ValueProperty = Template.GetProperty(F_TEMPLATE_KEY_VALUE);

		// Read flags
		const bool bHidden = Template.ReturnPropertyValue(F_TEMPLATE_KEY_HIDDEN, false);
		const bool bUnknown = Template.ReturnPropertyValue(F_TEMPLATE_KEY_UNKNOWN, false);
		const bool bReadOnly = Template.ReturnPropertyValue(F_TEMPLATE_KEY_READONLY, false);
		const bool bHasUnit = Template.IsProperty(F_TEMPLATE_KEY_UNIT);

		// Add to default
		m_DefaultProperties.SetProperty(Key, ValueProperty);

		// If unknown we use template value
		if (bUnknown)
			m_ChangedProperties.Remove(Key);

#ifdef TEST_REMOVE_UNCHANGED
		// Remove from changed properties if value is equal
		if (m_ChangedProperties.IsProperty(Key) && m_ChangedProperties.GetProperty(Key) == ValueProperty)
			m_ChangedProperties.Remove(Key);
#endif

		if (!bHidden)
		{
			// Create constraint if any
			FSharedPtr<FPropertyWidgetConstraint> Constraint;
			if (Template.IsMap(F_TEMPLATE_KEY_CONSTRAINT))
			{
				const auto& ConstraintProperties = Template.GetMap(F_TEMPLATE_KEY_CONSTRAINT);

				FString ConstraintType;
				F_VERIFY(ConstraintProperties.GetPropertyValue(F_TEMPLATE_KEY_CONSTRAINT_TYPE, ConstraintType));

				const FString ClassName = "FPropertyWidgetConstraint_" + ConstraintType;
				Constraint = FClassFactory::Create(ClassName);

				if (!Constraint || !Constraint->Construct(ConstraintProperties))
					Constraint.Reset();
			}

			// Create property widget
			FSharedPtr<FPropertyWidget> PropertyWidget;

			if (Template.IsMap(F_TEMPLATE_KEY_WIDGET))
			{
				const auto& WidgetProperties = Template.GetMap(F_TEMPLATE_KEY_WIDGET);

				FString WidgetType;
				F_VERIFY(WidgetProperties.GetPropertyValue(F_TEMPLATE_KEY_WIDGET_TYPE, WidgetType));

				// Create custom widget class
				PropertyWidget = New("FPropertyWidget" + WidgetType);
				F_ASSERT(PropertyWidget != nullptr);

				// Initialize widget
				PropertyWidget->SetWidgetProperties(WidgetProperties);

				// Set name if set
				if (WidgetProperties.IsKeyUsed(F_TEMPLATE_KEY_NAME))
					PropertyWidget->SetName(WidgetProperties.ReturnPropertyValue<FString>(F_TEMPLATE_KEY_NAME));
			}
			else
			{
				// Create a default widget class
				switch (ValueProperty.GetType())
				{
				case FProperty::T_BOOL:
					PropertyWidget = New<FPropertyWidgetCheckBox>();
					break;
				case FProperty::T_INT32:
					if (Constraint)
						PropertyWidget = Constraint->NewCustomPropertyWidget(GetThis());
					break;
				case FProperty::T_FLOAT32:
					if (Constraint && !bHasUnit)
						PropertyWidget = Constraint->NewCustomPropertyWidget(GetThis());
					if (!PropertyWidget)
						PropertyWidget = New<FPropertyWidgetFloat>();
					break;
				default:; // clang warning
				}

				if (!PropertyWidget)
					PropertyWidget = New<FPropertyWidgetTextBox>();
			}

			PropertyWidget->SetConstraint(Constraint);

			if (bHasUnit)
				F_VERIFY(PropertyWidget->SetWidgetProperties(Template));

			PropertyWidget->Initialize(this, Key, DisplayName, ValueProperty.GetType(), bReadOnly, bUnknown);

			rParent->AddChild(PropertyWidget);
		}
	}
	else
	{
		// Category
		FSharedPtr<FLabel> Label = New<FLabel>();
		Label->SetText(Key);
		Label->SetStyle("FPROPERTYGRID.CATEGORY");

		FSharedPtr<FTreeWidget> ChildTree = New<FTreeWidget>();
		ChildTree->SetRootWidget(Label);
		ChildTree->SetExpanded(true, false);

		m_TreeWidget->AddChild(ChildTree);

		rParent = ChildTree;
	}
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const
{
	rChildren.Clear();
	rChildren.PushBack(m_TreeWidget);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FPropertyGrid::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return m_TreeWidget->CalculateDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::SetProperty(const FString& Key, const FProperty& Property)
{
	F_ASSERT_MSG(Property.GetType() == GetProperty(Key).GetType(), "Type mismatch");

#ifdef TEST_REMOVE_UNCHANGED
	if (m_DefaultProperties.GetProperty(Key) == Property)
		m_ChangedProperties.RemoveProperty(Key);
	else
#endif
		m_ChangedProperties.SetProperty(Key, Property);

	InvokeEvent(m_ChangeEvent, new FWidgetEvent_PropertyChanged(m_ChangedProperties, Key));

	const auto It = m_PropertyEvents.Find(Key);
	if (It.IsValid())
		InvokeEvent(*It);
}

// ----------------------------------------------------------------
// Function:	ResetProperty
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyGrid::ResetProperty(const FString& Key)
{
	m_ChangedProperties.Remove(Key);

	InvokeEvent(m_ChangeEvent, new FWidgetEvent_PropertyChanged(m_ChangedProperties, Key));

	const auto It = m_PropertyEvents.Find(Key);
	if (It.IsValid())
		InvokeEvent(*It);
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description:	N/A
// ----------------------------------------------------------------
const FProperty& FPropertyGrid::GetProperty(const FString& Key)
{
	if (m_ChangedProperties.IsProperty(Key))
		return m_ChangedProperties.GetProperty(Key);

	F_ASSERT(m_DefaultProperties.IsProperty(Key));
	return m_DefaultProperties.GetProperty(Key);
}

// ----------------------------------------------------------------
// Function:	GetFinalProperties
// Description:	N/A
// ----------------------------------------------------------------
const FPropertyMapStringKey FPropertyGrid::GetFinalProperties() const
{
	FPropertyMapStringKey FinalProperties = m_ChangedProperties;
	FinalProperties.Join(m_DefaultProperties);
	return FinalProperties;
}

// ----------------------------------------------------------------
// Function:	IsPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyGrid::IsPropertyChanged(const FString& Key) const
{
	return m_ChangedProperties.IsProperty(Key);
}
