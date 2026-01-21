// ----------------------------------------------------------------
// File: system.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <ctime>
#include <cstdio>
#include <chrono>
#include <framework/base/io/file.h>
#include <framework/base/container/path.h>
#include "system.h"

F_ASSERT_STATIC(sizeof(fp32) == 4);
F_ASSERT_STATIC(sizeof(fp64) == 8);
F_ASSERT_STATIC(sizeof(int8) == 1);
F_ASSERT_STATIC(sizeof(int16) == 2);
F_ASSERT_STATIC(sizeof(int32) == 4);
F_ASSERT_STATIC(sizeof(int64) == 8);
F_ASSERT_STATIC(sizeof(uint8) == 1);
F_ASSERT_STATIC(sizeof(uint16) == 2);
F_ASSERT_STATIC(sizeof(uint32) == 4);
F_ASSERT_STATIC(sizeof(uint64) == 8);
F_ASSERT_STATIC(sizeof(pint) == sizeof(void*));
F_ASSERT_STATIC(sizeof(puint) == sizeof(void*));
F_ASSERT_STATIC(sizeof(float32) == 4);
F_ASSERT_STATIC(sizeof(float64) == 8);

#ifdef F_COMPILER_CL
#	pragma warning(push)
#	pragma warning(disable : 4073)
#	pragma init_seg(lib)
#	pragma warning(pop)
	static FSystem g_System;
#else
	static FSystem g_System __attribute__ ((init_priority (101)));
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FSystem
// Description: N/A
// ----------------------------------------------------------------
FSystem::FSystem()
{
	// Default to unbuffered stdout
	// Stdout in some cases defaults to fully buffered which is just confusing, especially during debugging or crashes
	// On the other hand line buffering makes no sense since almost all prints contain newlines so we might as well disable it
	setvbuf(stdout, NULL, _IONBF, BUFSIZ);

	// First attempt to initialize target platform
	PlatformInitialize();

	// Setup heap
	NMemoryManager::Initialize();

	// Alloc system info struct from heap so we can destruct in order
	m_SystemInfo.Reset(new FSystemInfo);

	// Get main thread handle
	m_MainThreadId = GetCallingThreadId();

	// Create mutex after system initialization
	m_MessageMutex.Reset(new FMutex);

	// Second attempt to initialize target platform, we can now do memory heap allocations
	PlatformInitialize2();

	// Third attempt to initialize target platform
	PlatformInitialize3();
}

// ----------------------------------------------------------------
// Function:	~FSystem
// Description: N/A
// ----------------------------------------------------------------
FSystem::~FSystem()
{
	F_ASSERT(m_Subsystems.GetNum() == 0);

	m_MessageMutex.Reset();
	m_SystemInfo.Reset();
	m_Subsystems.ClearAndDeallocate();

	NMemoryManager::DumpAllocations();
	NMemoryManager::Finalize();

	PlatformFinalize();
	PlatformFinalize2();
}

// ----------------------------------------------------------------
// Function:	AddSubsystem
// Description: N/A
// ----------------------------------------------------------------
void FSystem::AddSubsystem(FSubsystem* pSubsystem)
{
	F_ASSERT(m_Subsystems.Find(pSubsystem).IsInvalid());
	m_Subsystems.PushBack(pSubsystem);
}

// ----------------------------------------------------------------
// Function:	RemoveSubsystem
// Description: N/A
// ----------------------------------------------------------------
void FSystem::RemoveSubsystem(FSubsystem* pSubsystem)
{
	m_Subsystems.RemoveSwap(pSubsystem);
}

// ----------------------------------------------------------------
// Function:	BroadcastMessage
// Description: N/A
// ----------------------------------------------------------------
void FSystem::BroadcastMessage(const FSystemMessage& Msg)
{
	F_CRITICAL_SECTION_SCOPE(*m_MessageMutex);

	for (int i = 0; i < m_Subsystems.GetNum(); i++)
		m_Subsystems[i]->OnSystemMessage(Msg);
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Update(const FStepInfo& StepInfo)
{
	for (int i = 0; i < m_Subsystems.GetNum(); i++)
		m_Subsystems[i]->OnSystemUpdate(StepInfo);
}

// ----------------------------------------------------------------
// Function:	GetInstance
// Description: N/A
// ----------------------------------------------------------------
FSystem& FSystem::GetInstance()
{
	return g_System;
}

// ----------------------------------------------------------------
// Function:	GetLocalTime
// Description: N/A
// ----------------------------------------------------------------
int64 FSystem::GetLocalTime()
{
	return (int64)time(nullptr);
}

// ----------------------------------------------------------------
// Function:	GetLocalTime
// Description: N/A
// ----------------------------------------------------------------
void FSystem::GetLocalTime(int& rHour, int& rMin, int& rSec)
{
	const auto Now = std::chrono::system_clock::now();
	const std::chrono::zoned_time ZonedTime{ std::chrono::current_zone(), Now };
	const auto LocalTime = ZonedTime.get_local_time();
	const auto LocalDay = std::chrono::floor<std::chrono::days>(LocalTime);
	const std::chrono::hh_mm_ss TimeOfDay{ LocalTime - LocalDay };

	rHour = (int)TimeOfDay.hours().count();
	rMin = (int)TimeOfDay.minutes().count();
	rSec = (int)TimeOfDay.seconds().count();
}

// ----------------------------------------------------------------
// Function:	GetLocalDate
// Description: N/A
// ----------------------------------------------------------------
void FSystem::GetLocalDate(int& rYear, int& rMonth, int& rDay)
{
	const auto Now = std::chrono::system_clock::now();
	const std::chrono::zoned_time ZonedTime{ std::chrono::current_zone(), Now };
	const auto LocalTime = ZonedTime.get_local_time();
	const auto LocalDay = std::chrono::floor<std::chrono::days>(LocalTime);
	const std::chrono::year_month_day YearMonthDay{ LocalDay };

	rYear = (int)YearMonthDay.year();
	rMonth = (unsigned)YearMonthDay.month();
	rDay = (unsigned)YearMonthDay.day();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FSpinLock::Lock() const
{
	while (!TryLock())
		FSystem::ThreadYield();
}

// ----------------------------------------------------------------
// Function:	TryLock
// Description: N/A
// ----------------------------------------------------------------
bool FSpinLock::TryLock() const
{
	int Expected = 0;
	return m_Lock.compare_exchange_strong(Expected, 1, std::memory_order_acquire);
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FSpinLock::Unlock() const
{
	m_Lock.store(0, std::memory_order_release);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	main
// Description: N/A
// ----------------------------------------------------------------
int main(int nArgs, const char** ppArgs)
{
	extern int FMain(int nArgs, const char** ppArgs);

	// Update executable path
	FSystemInfo& rSysInfo = const_cast<FSystemInfo&>(FSystem::GetInstance().GetInfo());
	rSysInfo.m_ExeDirectoryPath = FPath::ConstructFilename(ppArgs[0]).GetDirectories();

	// Set platform string
#if defined F_PLATFORM_WINDOWS
	rSysInfo.m_PlatformString += "Windows";
#elif defined F_PLATFORM_LINUX
	rSysInfo.m_PlatformString += "Linux";
#elif defined F_PLATFORM_FREEBSD
	rSysInfo.m_PlatformString += "FreeBSD";
#else
	F_BREAKPOINT;
#endif

#if defined F_PLATFORM_SDL
	rSysInfo.m_PlatformString += ", SDL";
#endif

#if defined F_CPU_ARCH_X86
#	if defined F_CPU_FEATURE_32BIT
		rSysInfo.m_PlatformString += ", x86";
#	elif defined F_CPU_FEATURE_64BIT
		rSysInfo.m_PlatformString += ", x86-64";
#	else
		F_BREAKPOINT;
#	endif
#elif defined F_CPU_ARCH_ARM
#	if defined F_CPU_FEATURE_32BIT
		rSysInfo.m_PlatformString += ", ARM 32-bit";
#	elif defined F_CPU_FEATURE_64BIT
		rSysInfo.m_PlatformString += ", ARM 64-bit";
#	else
		F_BREAKPOINT;
#	endif
#else
	F_BREAKPOINT;
#endif

#if defined F_CPU_ENDIAN_LITTLE
	rSysInfo.m_PlatformString += ", LE";
#elif defined F_CPU_ENDIAN_BIG
	rSysInfo.m_PlatformString += ", BE";
#else
	F_BREAKPOINT;
#endif

#if defined F_DEBUG
	rSysInfo.m_DefinesUsed += "F_DEBUG ";
#endif
#if defined F_RELEASE
	rSysInfo.m_DefinesUsed += "F_RELEASE ";
#endif
#if defined F_PROFILE
	rSysInfo.m_DefinesUsed += "F_PROFILE ";
#endif
#if defined F_ANALYSE
	rSysInfo.m_DefinesUsed += "F_ANALYSE ";
#endif
#if defined F_ENABLE_ASSERT
	rSysInfo.m_DefinesUsed += "F_ENABLE_ASSERT ";
#endif
#if defined F_COMPILER_CL
	rSysInfo.m_DefinesUsed += "F_COMPILER_CL ";
#endif
#if defined F_COMPILER_CLANG
	rSysInfo.m_DefinesUsed += "F_COMPILER_CLANG ";
#endif
#if defined F_COMPILER_GCC
	rSysInfo.m_DefinesUsed += "F_COMPILER_GCC ";
#endif

	// Call main
	return FMain(nArgs, ppArgs);
}
