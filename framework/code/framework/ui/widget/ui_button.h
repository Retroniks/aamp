// ----------------------------------------------------------------
// File: ui_button.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/types/delegate.h>
#include <framework/base/container/string.h>
#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FButton
// Description:	N/A
// ----------------------------------------------------------------
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
	enum class LType
	{
		STANDARD,
		TOGGLE,
		TAB,
	};

	enum class LStatus
	{
		UP,
		DOWN,
	};

	FButton();
	~FButton() = default;

	// Setup button
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Update toggle button status
	virtual void Update(const FStepInfo&) override;
	// Paint button
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Mouse click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Mouse release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Mouse leave event
	virtual void OnMouseLeave(const FInputState&) override;

	// Start hint flash animation
	void Flash();
	// Set button text
	void SetText(const FString& Text);
	// Set button type
	void SetType(LType Type);
	// Set button status
	void SetStatus(LStatus Status);
	// Sets the event to invoke when clicking this button
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Sets the event to invoke when pressing this button
	void SetPressEvent(const FStringHash& Event) { m_PressEvent = Event; }
	// Sets the brushes used for painting the button
	void SetBrushes(const FHashKey& BrushUp, const FHashKey& BrushDown, const FHashKey& BrushDisabled);

	// Returns the button text
	const FString& GetText() const { return m_Text; }
	// Retruns the button status
	LStatus GetStatus() const { return m_Status; }

	// A delegate that return true if a toggle button is pressed
	FDelegate<bool()> m_IsTogglePressed;

protected:
	// Calculates the buttons desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Updates the brushes used for painting the button
	void UpdateBrushes();

private:
	FString m_Text;
	FStringHash m_Event;
	FStringHash m_PressEvent;
	FTime m_FlashStartTime;

	FHashKey m_BrushUp;
	FHashKey m_BrushDown;
	FHashKey m_BrushDisabled;

	LType m_Type = LType::STANDARD;
	LStatus m_Status = LStatus::UP;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
