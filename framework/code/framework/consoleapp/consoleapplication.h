// ----------------------------------------------------------------
// File: consoleapplication.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include <framework/base/system/subsystem.h>

class FInputDriver;
class FInputEvent;
class FInputState;

// ----------------------------------------------------------------
// Class:		FAnsiColor
// Description:	ANSI color codes for text console applications
// ----------------------------------------------------------------
enum class FAnsiColor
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
// Description:	Text console application base class
// ----------------------------------------------------------------
class FConsoleApplication : public FSubsystem
{
	F_CLASS_DECLARE(FConsoleApplication, FSubsystem);

public:
	FConsoleApplication();
	~FConsoleApplication();

	// Default main entry
	virtual int Main(int nArgs, const char** ppArgs);
	// Initialize application and create input driver
	virtual int Initialize(int nArgs, const char** ppArgs);
	// Finalize application
	virtual void Finalize();
	// Called when a input event is received
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) { }
	// Update application after input has been processed
	virtual void Update(const FStepInfo&) { }
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) override;

	// Request termination and returns passed exit code
	int Terminate(int ExitCode);
	// Returns true if application is terminating
	bool IsTerminating() const { return m_bTerminating; }

	// Show the console cursor
	void ShowCursor();
	// Hide the console cursor
	void HideCursor();
	// Reset the cursor to the default state
	void ResetCursor();
	// Clear the console screen
	void ClearScreen();

	// Set the cursor column (horizontal position)
	void SetCursorColumn(int x);
	// Set the cursor position
	void SetCursorPosition(int x, int y);
	// Set the cursor text color (foreground and optional background)
	void SetCursorColor(FAnsiColor Fore, FAnsiColor Back = FAnsiColor::BLACK);
	// Enable or disable colored text output
	void SetColoredText(bool bColoredText) { m_bColoredText = bColoredText; }

	// Returns the number of columns in the console screen
	int GetScreenColumns() const { return m_nColumns; }
	// Returns the number of rows in the console screen
	int GetScreenRows() const { return m_nRows; }

protected:
	// Create console input driver
	bool CreateInputDriver();
	// Destroy input driver
	void DestroyInputDriver();

private:
	// Initialize platform subsystems necessary for a console application
	void PlatformInitialize();
	// Finalize platform subsystems
	void PlatformFinalize();

private:
	FSharedPtr<FInputDriver> m_InputDrv;
	FSharedPtr<FInputState> m_InputState;

	int m_nColumns = 0;
	int m_nRows = 0;
	bool m_bColoredText = true;

	std::atomic<bool> m_bTerminating = false;
	int m_ExitCode = 0;
};
