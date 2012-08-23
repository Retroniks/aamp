// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertyview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "ui_propertyview.h"
#include "ui_propertywidgets.h"

#define F_TEMPLATEKEY_KEY			"Key"
#define F_TEMPLATEKEY_VALUE			"Value"
#define F_TEMPLATEKEY_CONSTRAINT	"Constraint"
#define F_TEMPLATEKEY_HIDDEN		"bHidden"
#define F_TEMPLATEKEY_READONLY		"bReadOnly"

F_CLASS_REGISTER(FPropertyView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyView::FPropertyView()
{
	m_TreeWidget = FClassFactory::Create<FTreeWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_TreeWidget, rArrangedWidget.GetLayoutRect(pStyle));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::Clear()
{
	m_ChangedProperties.Clear();
	m_DefaultProperties.Clear();
	m_TreeWidget->Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTemplate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::SetTemplate(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& ChangedProperties)
{
	m_TreeWidget->Clear();
	m_DefaultProperties.Clear();
	m_ChangedProperties = ChangedProperties;

	FPropertyTreeStringKey::LConstContainerIterator It = Template.GetContainerIterator();
	FSharedPtr<FTreeWidget> Parent = m_TreeWidget;

	while (It)
	{
		AddPropertyFromTemplate(**It, Parent);
		++It;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddPropertyFromTemplate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::AddPropertyFromTemplate(const FPropertyTreeStringKey& Template, FSharedPtr<FTreeWidget>& rParent)
{
	FString Key;
	FSharedPtr<FWidget> Widget;

	bool bValid = Template.GetValue(F_TEMPLATEKEY_KEY, Key);
	if (!bValid)
		return;

	if (Template.IsPropertyKeyUsed(F_TEMPLATEKEY_VALUE))
	{
		// Property
		F_ASSERT(!m_DefaultProperties.IsPropertyKeyUsed(Key));

		const FProperty& ValueProperty = Template.GetProperty(F_TEMPLATEKEY_VALUE);

		bool bHidden = Template.GetValue(F_TEMPLATEKEY_HIDDEN, false);
		bool bReadOnly = Template.GetValue(F_TEMPLATEKEY_READONLY, false);

		// Add to default
		m_DefaultProperties.SetProperty(Key, ValueProperty);

		if (!bHidden)
		{
			FSharedPtr<FPropertyWidget> PropertyWidget;

			switch (ValueProperty.GetType())
			{
			case FProperty::T_BOOL:
				PropertyWidget = FClassFactory::Create<FPropertyWidgetCheckBox>();
				break;
			//case FProperty::T_FLOAT32:
			//	Widget.Reset(FNew FGUIPropertyItem_Slider);
			//	break;
			default:
				PropertyWidget = FClassFactory::Create<FPropertyWidgetTextBox>();
				break;
			}

			// Create constraint if any
			if (Template.IsPropertyKeyUsed(F_TEMPLATEKEY_CONSTRAINT))
			{
				FString ClassName = "FPropertyWidgetConstraint_" + Template.GetValue<FString>(F_TEMPLATEKEY_CONSTRAINT);
				FSharedPtr<FPropertyWidgetConstraint> Constraint = FClassFactory::Create(ClassName);

				if (Constraint && Constraint->Construct(Template))
					PropertyWidget->SetConstraint(Constraint);
			}

			PropertyWidget->SetProperty(this, Key, ValueProperty.GetType());

			rParent->AddChild(PropertyWidget);
		}
	}
	else
	{
		// Category
		FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
		Label->SetText(Key);
		Label->SetMargin(FCanvasMargin(4, 8));
		Label->SetBackground("PROPERTYWIDGET");

		FSharedPtr<FTreeWidget> ChildTree = FClassFactory::Create<FTreeWidget>();
		ChildTree->SetWidget(Label);
		ChildTree->SetCollapsed(false);

		m_TreeWidget->AddChild(ChildTree);

		rParent = ChildTree;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetChildren
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const
{
	rChildren.Clear();
	rChildren.PushBack(m_TreeWidget);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::SetProperty(const FString& Key, const FProperty& Property)
{
	F_ASSERT2(Property.GetType() == GetProperty(Key).GetType(), "Type mismatch");

	m_ChangedProperties.SetProperty(Key, Property);

//	m_Signal_OnChange(FGUIPropertyListChangeEvent(m_This.Lock(), m_ChangedProperties));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyView::ResetProperty(const FString& Key)
{
	m_ChangedProperties.RemoveProperty(Key);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FProperty& FPropertyView::GetProperty(const FString& Key)
{
	if (m_ChangedProperties.IsPropertyKeyUsed(Key))
		return m_ChangedProperties.GetProperty(Key);

	F_ASSERT(m_DefaultProperties.IsPropertyKeyUsed(Key));
	return m_DefaultProperties.GetProperty(Key);
}
