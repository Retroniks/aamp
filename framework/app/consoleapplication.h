// ----------------------------------------------------------------
// File: consoleapplication.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include <framework/base/system/subsystem.h>

class FInputEvent;
class FInputState;

// ----------------------------------------------------------------
// Class:		FANSIColor
// Description: ANSI color codes for text console applications
// ----------------------------------------------------------------
enum class FANSIColor
{
	BLACK,
	DBLUE,
	DGREEN,
	DCYAN,
	DRED,
	DPURPLE,
	DYELLOW,
	DWHITE,
	GRAY,
	BLUE,
	GREEN,
	CYAN,
	RED,
	PURPLE,
	YELLOW,
	WHITE
};

// ----------------------------------------------------------------
// Class:		FConsoleApplication
// Description: Text console application base class
// ----------------------------------------------------------------
class FConsoleApplication : public FSubsystem
{
	F_CLASS_DECLARE(FConsoleApplication, FSubsystem);

public:
	FConsoleApplication();
	~FConsoleApplication();

	// Main entry
	int Main(int nArgs, const char** ppArgs);

	// Initialize app
	virtual bool Initialize(int /*nArgs*/, const char** /*ppArgs*/) { return true; }
	// Finalize app
	virtual void Finalize() { }
	// Called when a input event is received
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) { }
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) override;

	// Terminate application
	void Terminate();
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

	// Show the console cursor
	void ShowCursor();
	// Hide the console cursor
	void HideCursor();
	// Reset the cursor to the default state
	void ResetCursor();
	// Clear the console screen
	void ClearScreen();
	// Flush the console output buffer
	void Flush();

	// Set the cursor column (horizontal position)
	void SetCursorColumn(int x);
	// Set the cursor position
	void SetCursorPosition(int x, int y);
	// Set the cursor text color (foreground and optional background)
	void SetCursorColor(FANSIColor Fore, FANSIColor Back = FANSIColor::BLACK);
	// Enable or disable colored text output
	void SetColoredText(bool bColoredText) { m_bColoredText = bColoredText; }

private:
	// Initialize platform subsystems necessary for a console application
	void PlatformInitialize();
	// Finalize platform subsystems
	void PlatformFinalize();

private:
	FSharedPtr<FInputState> m_InputState;
	bool m_bTerminate = false;
	bool m_bColoredText = true;
};
