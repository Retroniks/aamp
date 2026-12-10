// ----------------------------------------------------------------
// File: fileformatsdialog.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_listwidgets.h>
#include "fileformatsdialog.h"

F_CLASS_REGISTER(AFileFormatsDialog);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool AFileFormatsDialog::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	FPropertyMapStringKey Formats;
	if (FPropertyUtil::ParseText("fileformats.upf", Formats))
		AddRows(Formats);

	m_EventHandler.Register("FileFormats:Close", FDelegateFactory::Create<&LThisClass::Event_OnClose>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
void AFileFormatsDialog::Open(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout)
{
	FSharedPtr<AFileFormatsDialog> Dialog = pUI->InstanceLayout("fileformatsdialog");
	Dialog->OpenWindow(LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, true);
}

// ----------------------------------------------------------------
// Function:	AddRows
// Description:	N/A
// ----------------------------------------------------------------
void AFileFormatsDialog::AddRows(const FPropertyMapStringKey& Formats)
{
	FString Text;
	FString Brush;
	FSharedPtr<FCompoundWidgetLinear> Rows = FindChildChecked("FileFormats.Rows");

	for (auto It = Formats.GetIterator(); It.IsValid(); ++It)
	{
		if (It->IsMap())
		{
			const FPropertyMapStringKey& Entry = It->GetMap();
			if (Entry.GetPropertyValue("Text", Text))
			{
				FSharedPtr<FIconStringListWidget> Row = Rows->New<FIconStringListWidget>();
				Row->GetFlagsRef().Add(FWidget::FLAG_DISABLED);
				Row->SetText(Text);

				if (Entry.GetPropertyValue("Brush", Brush))
					Row->SetIcon(Brush);

				Rows->AddChild(Row);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	Event_OnClose
// Description:	N/A
// ----------------------------------------------------------------
bool AFileFormatsDialog::Event_OnClose(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	CloseWindow(RETURNCODE_OK);

	return true;
}
