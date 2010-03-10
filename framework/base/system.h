// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SYSTEM
#define FRAMEWORK_SYSTEM

#include "base.h"
#include "signal.h"

namespace NFramework
{
	typedef void*	FCond;
	typedef void*	FMutex;
	typedef pint	FThread;
	typedef int		FAtomic;
	typedef void	(*FThreadFunc)(void *);

	const FCond		F_COND_INVALID		= 0;
	const FMutex	F_MUTEX_INVALID		= 0;
	const FThread	F_THREAD_INVALID	= -1;

	// ----------------------------------------------------------------
	// System initialization

	// Initializes the target system
	void FSystemInitilize();
	// Finalizes the target system
	void FSystemFinalize();

	// ----------------------------------------------------------------
	// Operating System

	// Returns the local time
	void FGetLocalTime(int &rHour, int &rMin, int &rSec);
	// Returns the local date
	void FGetLocalDate(int &rYear, int &rMonth, int &rDay);
	// Returns the elapsed time since program start in 32-bit precision
	fp32 FGetTime32();
	// Returns the elapsed time since program start in 64-bit precision
	fp64 FGetTime64();
	// Sleep for the specified amount of seconds
	void FSleep(fp32 Seconds);
	// Trace a message (to stdout, loggers etc)
	void FTraceMsg(const char *pFmt, ...);
	// Copy a file
	bool FFileCopy(const CString &SourceFile, const CString &DestFile);
	// Checks if a file exists
	bool FFileExist(const CString &Filename);
	// Creates a new directory
	bool FCreateDirectory(const CString &Directory);
	// Set current working directory
	void FSetCurrentDirectory(const CString &Path);
	// Traverse all files in a directory and subdirectories
	bool FTraverseDirectory(const class CFilePath &, bool bRecursive, class CTraverseCallback *);

	// ----------------------------------------------------------------
	// Threading

	// Create a new thread
	FThread	FThreadCreate(FThreadFunc pfnFunc, void *pData = 0x0);
	// Returns the id of the active thread
	FThread	FThreadGetId();
	// Destroy the specified thread
	void	FThreadDestroy(FThread hThread);
	// Wait for the specified thread to finish
	void	FThreadWait(FThread hThread);
	// Returns true if the specified thread is running
	bool	FThreadIsActive(FThread hThread);

	// POSIX condition variables
	FCond	FCondCreate();
	void	FCondDestroy(FCond);
	void	FCondWait(FCond, FMutex);
	void	FCondSignal(FCond);
	void	FCondBroadcast(FCond);

	// ----------------------------------------------------------------
	// Mutex
	FMutex	FMutexCreate(bool bLock = false);
	void	FMutexDestroy(FMutex hMutex);
	void	FMutexLock(FMutex hMutex);
	void	FMutexUnlock(FMutex hMutex);

	// ----------------------------------------------------------------
	// Atomics
	void	FAtomicIncr(FAtomic &);
	void	FAtomicDecr(FAtomic &);

	// ----------------------------------------------------------------
	// CPU
	int						FGetNumProcessors();
	template <class T> void	FByteSwapLEtoCPU(T &v);
	template <class T> void	FByteSwapBEtoCPU(T &v);
	template <class T> void	FByteSwapCPUtoLE(T &v);
	template <class T> void	FByteSwapCPUtoBE(T &v);

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTraverseCallback
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTraverseCallback
	{
	public:
		virtual void OnFile(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnDirectory(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnLeaveDirectory() { }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSignalContext
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSignalContext
	{
	public:
		static CSignal0 ms_AbortSignal;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMutex
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMutex
	{
	public:
		CMutex();
		CMutex(FMutex hMutex);
		CMutex(const CMutex &);
		~CMutex();

		void	Lock();
		void	Unlock();
		operator FMutex	() const { return m_hMutex; }

	private:
		void operator = (const CMutex &) {}

	private:
		FMutex m_hMutex;
		bool m_bOwner : 1;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCond
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCond
	{
		F_CLASS_COPYPROTECT(CCond);

	public:
		CCond();
		~CCond();

		void Wait(const CMutex &);
		void Signal();
		void Broadcast();

	private:
		FCond m_hCond;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CLock
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CLock
	{
	public:
		CLock(CMutex Mutex) : m_Mutex(Mutex)	{ m_Mutex.Lock(); }
		~CLock()								{ m_Mutex.Unlock(); }

	private:
		CMutex m_Mutex;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, int TSIZE>
	class TByteSwapper
	{
	public:
		static void Swap(T &v)
		{
			T Copy = v;

			int8 *pSrc = (int8*)&Copy + TSIZE - 1;
			int8 *pDst = (int8*)&v;

			for (int i = 0; i < TSIZE; i++)
				*pDst++ = *pSrc--;
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 8-bit
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TByteSwapper<T, 1>
	{
	public:
		static void Swap(T &v) { }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 16-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TByteSwapper<T, 2>
	{
	public:
		static void Swap(T &v) { v = (v>>8)|((v&0xFF)<<8); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 32-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <>
	class TByteSwapper<int32, 4>
	{
	public:
		static void Swap(int32 &v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 32-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <>
	class TByteSwapper<uint32, 4>
	{
	public:
		static void Swap(uint32 &v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
	};

#if defined F_CPU_ENDIAN_LITTLE
	template<class T> void FByteSwapLEtoCPU(T &v) { }
	template<class T> void FByteSwapBEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapCPUtoLE(T &v) { }
	template<class T> void FByteSwapCPUtoBE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> void FByteSwapLEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapBEtoCPU(T &v) { }
	template<class T> void FByteSwapCPUtoLE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapCPUtoBE(T &v) { }
#else
	#error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Macros
#define F_LOCK(x) CLock Lock__(x)

#endif
