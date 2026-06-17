// ----------------------------------------------------------------
// File: base_std_platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <thread>
#include <chrono>

#include <framework/base/system/system.h>

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Initialize()
{
}

// ----------------------------------------------------------------
// Function:	Initialize2
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Initialize2(FSystemInfo* pSystemInfo)
{
	// Retrieve hardware thread count
	pSystemInfo->m_nHardwareThreads = std::thread::hardware_concurrency();
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Finalize()
{
}

// ----------------------------------------------------------------
// Function:	ThreadSleep
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::ThreadSleep(FDuration Duration)
{
	std::this_thread::sleep_for(std::chrono::nanoseconds(Duration.ToNanoseconds()));
}

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::ThreadYield()
{
	std::this_thread::yield();
}

// ----------------------------------------------------------------
// Function:	GetCallingThreadId
// Description:	N/A
// ----------------------------------------------------------------
FThreadId FPlatform::GetCallingThreadId()
{
	const auto ThreadHash = std::hash<std::thread::id>()(std::this_thread::get_id());
	return FThreadId{ThreadHash};
}

// ----------------------------------------------------------------
// Function:	GetPerformanceCounter
// Description:	N/A
// ----------------------------------------------------------------
uint64 FPlatform::GetPerformanceCounter()
{
	return std::chrono::high_resolution_clock::now().time_since_epoch().count();
}

// ----------------------------------------------------------------
// Function:	GetPerformanceFrequency
// Description:	N/A
// ----------------------------------------------------------------
uint64 FPlatform::GetPerformanceFrequency()
{
	return 1000000000ULL;
}

// ----------------------------------------------------------------
// Function:	GetTime
// Description:	N/A
// ----------------------------------------------------------------
FTime FPlatform::GetTime()
{
	return FTime::FromNanoseconds(int64(GetPerformanceCounter()));
}

// ----------------------------------------------------------------
// Function:	SetClipboardText
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::SetClipboardText(const FString& /*Text*/)
{
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description:	N/A
// ----------------------------------------------------------------
FString FPlatform::GetClipboardText()
{
	return "";
}

// ----------------------------------------------------------------
// Function:	GetUserPreferenceDirectory
// Description:	N/A
// ----------------------------------------------------------------
FPath FPlatform::GetUserPreferenceDirectory(const FString& Organization, const FString& AppName)
{
	return GetUserPreferenceDirectoryNative(Organization, AppName);
}
