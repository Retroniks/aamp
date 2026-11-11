// ----------------------------------------------------------------
// File: ui_propertygrid.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/widget/ui_label.h>
#include "ui_propertygrid.h"
#include "ui_propertywidgets.h"

static const FStringKey TemplateKeyKey = "Key";
static const FStringKey TemplateKeyValue = "Value";
static const FStringKey TemplateKeyName = "Name";
static const FStringKey TemplateKeyEvent = "Event";
static const FStringKey TemplateKeyWidget = "Widget";
static const FStringKey TemplateKeyWidgetType = "Type";
static const FStringKey TemplateKeyHidden = "bHidden";
static const FStringKey TemplateKeyUnknown = "bUnknown";
static const FStringKey TemplateKeyReadOnly = "bReadOnly";
static const FStringKey TemplateKeyDisplayName = "DisplayName";
static const FStringKey TemplateKeyUnit = "Unit";
static const FStringKey TemplateKeyConstraint = "Constraint";
static const FStringKey TemplateKeyConstraintType = "Type";

F_CLASS_REGISTER(FPropertyGrid);

//#define TEST_REMOVE_UNCHANGED

// ----------------------------------------------------------------
// Function:	GetDisplayNameFromKey
// Description:	Splits the key into words and leaves out the b prefix of a bool key
// ----------------------------------------------------------------
static FString GetDisplayNameFromKey(const FString& Key)
{
	const int nKeyLength = Key.GetLength();
	const int iFirst = nKeyLength >= 2 && Key[0] == 'b' && FStringTools::IsUpper(Key[1]) ? 1 : 0;

	bool bWasUpper = true;
	FString DisplayName;
	DisplayName.Reserve(nKeyLength);

	for (int i = iFirst; i < nKeyLength; i++)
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

	m_ChangeEvent = Properties.ReturnPropertyValue<FString>("ChangeEvent", "");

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
	FStringKey Key;
	FString DisplayName;
	FSharedPtr<FWidget> Widget;

	const bool bValid = Template.GetPropertyValue(TemplateKeyKey, Key);
	if (!bValid)
		return;

	// Store per-property event if defined
	FString PropertyEvent;
	if (Template.GetPropertyValue(TemplateKeyEvent, PropertyEvent))
		m_PropertyEvents[Key] = FStringHash(PropertyEvent);

	if (Template.IsProperty(TemplateKeyValue))
	{
		// Property
		F_ASSERT(!m_DefaultProperties.IsKeyUsed(Key));

		// The display name (name shown in the UI) is either the set or we use the key name
		if (!Template.GetPropertyValue(TemplateKeyDisplayName, DisplayName))
			DisplayName = GetDisplayNameFromKey(Key);

		// Get value property
		const FProperty& ValueProperty = Template.GetProperty(TemplateKeyValue);

		// Read flags
		const bool bHidden = Template.ReturnPropertyValue(TemplateKeyHidden, false);
		const bool bUnknown = Template.ReturnPropertyValue(TemplateKeyUnknown, false);
		const bool bReadOnly = Template.ReturnPropertyValue(TemplateKeyReadOnly, false);
		const bool bHasUnit = Template.IsProperty(TemplateKeyUnit);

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
			if (Template.IsMap(TemplateKeyConstraint))
			{
				const auto& ConstraintProperties = Template.GetMap(TemplateKeyConstraint);

				FString ConstraintType;
				F_VERIFY(ConstraintProperties.GetPropertyValue(TemplateKeyConstraintType, ConstraintType));

				const FString ClassName = "FPropertyWidgetConstraint_" + ConstraintType;
				Constraint = FClassFactory::Create(ClassName);

				if (!Constraint || !Constraint->Construct(ConstraintProperties))
					Constraint.Reset();
			}

			// Create property widget
			FSharedPtr<FPropertyWidget> PropertyWidget;

			if (Template.IsMap(TemplateKeyWidget))
			{
				const auto& WidgetProperties = Template.GetMap(TemplateKeyWidget);

				FString WidgetType;
				F_VERIFY(WidgetProperties.GetPropertyValue(TemplateKeyWidgetType, WidgetType));

				// Create custom widget class
				PropertyWidget = New("FPropertyWidget" + WidgetType);
				F_ASSERT(PropertyWidget != nullptr);

				// Initialize widget
				PropertyWidget->SetWidgetProperties(WidgetProperties);

				// Set name if set
				if (WidgetProperties.IsKeyUsed(TemplateKeyName))
					PropertyWidget->SetName(WidgetProperties.ReturnPropertyValue<FString>(TemplateKeyName));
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
					if (Constraint && !bHasUnit)
						PropertyWidget = Constraint->NewCustomPropertyWidget(GetThis());
					break;
				case FProperty::T_FLOAT32:
					if (Constraint && !bHasUnit)
						PropertyWidget = Constraint->NewCustomPropertyWidget(GetThis());
					if (!PropertyWidget)
						PropertyWidget = New<FPropertyWidgetFloat>();
					break;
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
		Label->SetStyle("FPropertyGrid.Category");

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
void FPropertyGrid::SetProperty(const FStringKey& Key, const FProperty& Property)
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
void FPropertyGrid::ResetProperty(const FStringKey& Key)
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
const FProperty& FPropertyGrid::GetProperty(const FStringKey& Key)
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
bool FPropertyGrid::IsPropertyChanged(const FStringKey& Key) const
{
	return m_ChangedProperties.IsProperty(Key);
}
