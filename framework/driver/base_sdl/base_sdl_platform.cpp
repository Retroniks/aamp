// ----------------------------------------------------------------
// File: base_sdl_platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <thread>
#include <chrono>
#include <SDL3/SDL.h>
#include <framework/base/system/system.h>
#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Initialize()
{
	// Initialize SDL
	SDL_Init(0);

	// Log SDL version
	{
		constexpr int CompiledVersion = SDL_VERSION;
		const int RuntimeVersion = SDL_GetVersion();

		FLog::Info("[SDLApp] SDL version %d.%d.%d (runtime %d.%d.%d)",
			SDL_VERSIONNUM_MAJOR(CompiledVersion), SDL_VERSIONNUM_MINOR(CompiledVersion), SDL_VERSIONNUM_MICRO(CompiledVersion),
			SDL_VERSIONNUM_MAJOR(RuntimeVersion), SDL_VERSIONNUM_MINOR(RuntimeVersion), SDL_VERSIONNUM_MICRO(RuntimeVersion)
		);

		F_ASSERT_MSG(CompiledVersion == RuntimeVersion, "sdl3.dll version mismatch");
	}
}

// ----------------------------------------------------------------
// Function:	Initialize2
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Initialize2(FSystemInfo* pSystemInfo)
{
	// Retrieve hardware thread count
	pSystemInfo->m_nHardwareThreads = SDL_GetNumLogicalCPUCores();
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Finalize()
{
	// Terminate SDL
	SDL_Quit();
}

// ----------------------------------------------------------------
// Function:	ThreadSleep
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::ThreadSleep(FDuration Duration)
{
	SDL_DelayNS(Uint64(Duration.ToNanoseconds()));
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
	return SDL_GetCurrentThreadID();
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
void FPlatform::SetClipboardText(const FString& Text)
{
	SDL_SetClipboardText(Text.GetPtr());
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description:	N/A
// ----------------------------------------------------------------
FString FPlatform::GetClipboardText()
{
	return SDL_GetClipboardText();
}

// ----------------------------------------------------------------
// Function:	GetUserPreferenceDirectory
// Description:	N/A
// ----------------------------------------------------------------
FPath FPlatform::GetUserPreferenceDirectory(const FString& Organization, const FString& AppName)
{
	char* pPath = SDL_GetPrefPath(Organization.GetPtr(), AppName.GetPtr());
	const FPath Path = FPath::ConstructDirectory(pPath);
	SDL_free(pPath);
	return Path;
}
