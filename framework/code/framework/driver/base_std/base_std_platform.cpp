// ----------------------------------------------------------------
// File: base_std_platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <thread>
#include <chrono>
#include <ctime>

#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>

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
	std::this_thread::sleep_for(std::chrono::nanoseconds(Duration.ToNanosecondsI64()));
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
	// Scaled by the period numerator so the reported frequency is exact for any tick period
	const std::chrono::steady_clock::duration SinceEpoch = std::chrono::steady_clock::now().time_since_epoch();

	return uint64(SinceEpoch.count()) * uint64(std::chrono::steady_clock::period::num);
}

// ----------------------------------------------------------------
// Function:	GetPerformanceFrequency
// Description:	N/A
// ----------------------------------------------------------------
uint64 FPlatform::GetPerformanceFrequency()
{
	return uint64(std::chrono::steady_clock::period::den);
}

// ----------------------------------------------------------------
// Function:	GetLocalDateAndTime
// Description:	N/A
// ----------------------------------------------------------------
bool FPlatform::GetLocalDateAndTime(FDate& rDate, FTimeOfDay& rTimeOfDay)
{
	// A single sample yields the date, the seconds and the milliseconds, so they cannot disagree
	const std::chrono::system_clock::duration SinceEpoch = std::chrono::system_clock::now().time_since_epoch();
	const std::chrono::seconds SecondsSinceEpoch = std::chrono::duration_cast<std::chrono::seconds>(SinceEpoch);
	const int32 Millisecond = int32(std::chrono::duration_cast<std::chrono::milliseconds>(SinceEpoch - SecondsSinceEpoch).count());
	const time_t t = time_t(SecondsSinceEpoch.count());

	// std::localtime returns a pointer to a shared static, so the conversion must be serialized
	static FMutex LocalTimeMutex;
	F_CRITICAL_SECTION_SCOPE(LocalTimeMutex);

	const tm* pInfo = std::localtime(&t);
	if (pInfo == nullptr)
		return false;

	// tm_sec can be 60 during a leap second which a time of day does not represent
	const int32 Second = FMin(int32(pInfo->tm_sec), 59);

	rDate = FDate::FromComponents(int32(pInfo->tm_year) + 1900, int32(pInfo->tm_mon) + 1, int32(pInfo->tm_mday));
	rTimeOfDay = FTimeOfDay::FromComponents(int32(pInfo->tm_hour), int32(pInfo->tm_min), Second, Millisecond);

	return true;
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
