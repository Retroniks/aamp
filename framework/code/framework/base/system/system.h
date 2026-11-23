// ----------------------------------------------------------------
// File: system.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/mutex.h>
#include "../platform/platform.h"
#include "subsystem.h"

class FSystem;
class FStepInfo;

// ----------------------------------------------------------------
// Struct:		FSystemInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FSystemInfo
{
	// Application name set by F_APPLICATION_IDENTITY
	FString m_ApplicationName;
	// Organization name set by F_APPLICATION_IDENTITY
	FString m_ApplicationOrganization;
	// Path to executable directory
	FPath m_ExeDirectoryPath;
	// String describing the system (OS, CPU etc)
	FString m_PlatformString;
	// String describing the compilation defines used
	FString m_DefinesUsed;
	// Number of hardware threads
	int32 m_nHardwareThreads;
};

// ----------------------------------------------------------------
// Struct:		FApplicationIdentity
// Description:	Sets the name and organization in system info
// ----------------------------------------------------------------
struct FApplicationIdentity
{
	FApplicationIdentity(const char* pOrganization, const char* pName);
};

// Macro to set application name and organization from executable source
#define F_APPLICATION_IDENTITY(Organization, Name) static FApplicationIdentity g_ApplicationIdentity(Organization, Name)

// ----------------------------------------------------------------
// Struct:		FSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
struct FSystemMessage
{
	enum LType
	{
		BREAK,					// ^C or ^Break was pressed
		TERMINATE,				// Request to terminate application
		DEVICE_CHANGE,			// A change to the hardware configuration
		DISPLAY_MODE_CHANGE,	// A change to the display mode
		CONSOLE_SIZE_CHANGE,	// A change to the console size
	};

	// Type
	LType m_Type;
	// Parameters
	int32 m_aParameters[3];
};

// ----------------------------------------------------------------
// Class:		FSystem
// Description:	Subsystem orchestrator and application singleton
//				Completely thread-safe
// ----------------------------------------------------------------
class FSystem
{
public:
	FSystem();
	~FSystem();

	// Add subsystem instance
	void AddSubsystem(FSubsystem*);
	// Remove subsystem instance
	void RemoveSubsystem(FSubsystem*);
	// Returns a pointer to the subsystem of the specified type
	template <typename T> T* FindSubsystem();
	// Update all subsystems
	void Update(const FStepInfo&);

	// Post a message to all subsystems
	void BroadcastMessage(const FSystemMessage&);
	// Retrieve system info
	const FSystemInfo& GetInfo() const { return *m_SystemInfo; }

	// Returns the global system instance
	static FSystem& GetInstance();
	// Returns true if the calling thread is the main thread
	static bool IsMainThread() { return FPlatform::GetCallingThreadId() == GetInstance().m_MainThreadId; }

	// Record that a break signal was received and notify the subsystems
	static void RequestBreak();
	// Returns true if ^C or ^Break has been received, safe to call from any thread
	static bool IsBreakRequested();

private:
	FUniquePtr<FMutex> m_MessageMutex;
	FUniquePtr<FSystemInfo> m_SystemInfo;
	FArray<FSubsystem*> m_Subsystems;
	FThreadId m_MainThreadId;
};

// ----------------------------------------------------------------
// Function:	FindSubsystem
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T* FSystem::FindSubsystem()
{
	for (int i = m_Subsystems.GetNum(); i--;)
	{
		if (m_Subsystems[i]->IsClass<T>())
			return static_cast<T*>(m_Subsystems[i]);
	}

	return nullptr;
}
