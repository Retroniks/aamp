// ----------------------------------------------------------------
// File: application.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/stepinfo.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/system/subsystem.h>
#include <framework/base/text/commandline.h>
#include <framework/input/inputdrv.h>
#include "cursor.h"
#include "frameratelimiter.h"

class FWindow;
struct FWindowDesc;

// ----------------------------------------------------------------
// Class:		FApplication
// Description:	Graphical application base class
// ----------------------------------------------------------------
class FApplication : public FSubsystem
{
	F_CLASS_DECLARE(FApplication, FSubsystem);

public:
	struct LOptions
	{
		// FInputInstallFlags
		int m_InputInstallFlags = 0;
		// Allow the OS screensaver and display sleep while the application runs
		bool m_bAllowScreenSaver = false;
	};

	struct LDisplayProperties
	{
		// Native or desktop resolution
		ivec2 m_Resolution;
		// Refresh rate in Hz
		float32 m_RefreshRate;
	};

	FApplication();
	~FApplication();

	// Main entry
	int Main(int nArgs, const char** ppArgs);

	// Initialize application
	virtual int Initialize(int nArgs, const char** ppArgs, LOptions);
	// Finalize application
	virtual void Finalize();
	// Update frame
	virtual void Update(const FStepInfo&);
	// Begin render callback
	virtual void BeginRender() { }
	// Render window
	virtual void Render(FWindow*, const FStepInfo&) pure;
	// Wait until rendered frames are presented
	virtual void WaitForPresent() { }

	// Called when a input event is received
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) { }
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) override;

	// Create new window
	FSharedPtr<FWindow> CreateWindow(const FWindowDesc&);
	// Returns pointer to window from handle
	FSharedPtr<FWindow> GetWindowFromHandle(int hWindow) const;

	// Get number of displays
	int GetDisplayCount() const;
	// Returns native or desktop resolution of the primary display
	LDisplayProperties GetDisplayProperties(int iDisplay) const;

	// Request termination and returns passed exit code
	int Terminate(int ExitCode);
	// Returns true if application is terminating
	bool IsTerminating() const { return m_bTerminating; }
	// Returns true if main loop runs
	bool IsRunning() const { return m_bRunning; }

	// Allocate and attach a console window
	bool OpenConsole();
	// Close and detach the console window
	void CloseConsole();
	// Returns true if a console window is currently open
	bool IsConsoleOpen() const { return m_bConsoleOpen; }

	// Set OS mouse cursor
	void SetCursor(FSystemCursor Cursor);
	// Returns the current OS mouse cursor
	FSystemCursor GetCursor() const { return m_CurrentCursor; }

	// Set the maximum frames-per-second we want the application to run at
	void SetMaxFPS(float32 FPS) { m_FrameRateLimiter.SetMaxFPS(FPS); }
	// Returns the step info structure
	const FStepInfo& GetStepInfo() const { return m_StepInfo; }
	// Returns the input state
	const FInputState& GetInputState() const;
	// Returns the input state
	const FInputDriver* GetInputDriver() const { return m_InputDrv.GetPtr(); }
	// Returns parsed command line
	const FCommandLine& GetCommandLine() const { return m_CommandLine; }

protected:
	// Collect command line definition
	virtual bool CollectCommandLineDefs(FCommandLineDefCollector& rDefCollector) const;

private:
	// Initialize platform subsystems necessary for a graphical application
	void PlatformInitialize();
	// Finalize platform subsystems
	void PlatformFinalize();

private:
	FArray<FWeakPtr<FWindow>> m_Windows;
	FSharedPtr<FInputDriver> m_InputDrv;
	FSharedPtr<FInputState> m_InputState;
	FCommandLine m_CommandLine;
	FCommandLineDefCollector m_CommandLineDefCollector;
	FStepInfo m_StepInfo;
	FFrameRateLimiter m_FrameRateLimiter;
	FSystemCursor m_CurrentCursor = FSystemCursor::DEFAULT;
	std::atomic<bool> m_bTerminating = false;
	bool m_bRunning = false;
	bool m_bConsoleOpen = false;
	int m_ExitCode = 0;
};
