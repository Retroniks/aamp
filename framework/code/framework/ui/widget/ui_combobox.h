// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_event.h>

class FMenu;

// ----------------------------------------------------------------
// Class:		FButton
// Description:	N/A
// ----------------------------------------------------------------
class FComboBox : public FWidget
{
	F_CLASS_DECLARE(FComboBox, FWidget);

public:
	FComboBox();
	~FComboBox();

	// Setup combo box
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Saves the selected value
	virtual void SaveUserSettings(FPropertyMapStringKey&) const override;
	// Mouse click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Paint combo box
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Sets the event to invoke when changing the value
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Set selected dropdown value index
	void SetSelected(const int iValue);
	// Set selected dropdown value. Must be one of the values previously set with SetValues
	void SetSelected(const FString& Value);
	// Set dropdown values
	void SetValues(const FArray<FString>& Values);

	// Returns the index to the selected value or -1 for a user-entered value
	int GetSelectedIndex() const { return m_iSelected; }
	// Returns the selected value
	const FString& GetSelectedValue() const { return m_Values[m_iSelected]; }
	// Returns all dropdown values
	const FArray<FString>& GetValues() const { return m_Values; }

private:
	// Calculates the buttons desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Set value event
	bool Event_SetValue(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Create menu for selecting item
	FSharedPtr<FMenu> CreateMenu();
	// Generates an event name from an menu item index
	FStringHash GetMenuItemEventName(int iItem);

private:
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<FMenu> m_Menu;
	FArray<FString> m_Values;
	FStringHash m_Event;
	FHashKey m_DropDownStyle;

	// Index to the selected value or -1 for a user-entered value
	int m_iSelected;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
