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
	typedef void*	CondT;
	typedef void*	MutexT;
	typedef pint	ThreadT;
	typedef int		AtomicT;
	typedef void	(*ThreadFunc)(void *);

	const CondT		SYS_COND_INVALID = 0;
	const MutexT	SYS_MUTEX_INVALID = 0;
	const ThreadT	SYS_THREAD_INVALID = -1;

	// ----------------------------------------------------------------
	// System initialization

	// Initialize the platform
	void Sys_Initialize();
	// Finalize the platform
	void Sys_Finalize();

	// ----------------------------------------------------------------
	// Operating System

	// Returns the local time
	void Sys_GetLocalTime(int &rHour, int &rMin, int &rSec);
	// Returns the local date
	void Sys_GetLocalDate(int &rYear, int &rMonth, int &rDay);
	// Returns the elapsed time since program start in 32-bit precision
	fp32 Sys_GetTime32();
	// Returns the elapsed time since program start in 64-bit precision
	fp64 Sys_GetTime64();
	// Sleep for the specified amount of seconds
	void Sys_Sleep(fp32 Seconds);
	// Trace a message (to stdout, loggers etc)
	void Sys_TraceMsg(const char *pFmt, ...);
	// Copy a file
	bool Sys_FileCopy(const CString &SourceFile, const CString &DestFile);
	// Checks if a file exists
	bool Sys_FileExist(const CString &Filename);
	// Creates a new directory
	bool Sys_CreateDirectory(const CString &Directory);
	// Set current working directory
	void Sys_SetCurrentDirectory(const CString &Path);
	// Traverse all files in a directory and subdirectories
	bool Sys_TraverseDirectory(const class CFilePath &, bool bRecursive, class CTraverseCallback *);

	// ----------------------------------------------------------------
	// Threading

	// Create a new thread
	ThreadT	Sys_ThreadCreate(ThreadFunc pfnFunc, void *pData = 0x0);
	// Destroy the specified thread
	void Sys_ThreadDestroy(ThreadT hThread);
	// Wait for the specified thread to finish
	void Sys_ThreadWait(ThreadT hThread);
	// Returns true if the specified thread is running
	bool Sys_ThreadIsActive(ThreadT hThread);
	// Returns the id of the active thread
	ThreadT	Sys_ThreadGetId();

	//		POSIX condition variables
	CondT	Sys_CondCreate();
	void	Sys_CondDestroy(CondT);
	void	Sys_CondWait(CondT, MutexT);
	void	Sys_CondSignal(CondT);
	void	Sys_CondBroadcast(CondT);

	// ----------------------------------------------------------------
	// Mutex
	MutexT	Sys_MutexCreate(bool bLock = false);
	void	Sys_MutexDestroy(MutexT hMutex);
	void	Sys_MutexLock(MutexT hMutex);
	void	Sys_MutexUnlock(MutexT hMutex);

	// ----------------------------------------------------------------
	// Atomics
	void	Sys_AtomicIncrement(AtomicT &);
	void	Sys_AtomicDecrement(AtomicT &);

	// ----------------------------------------------------------------
	// CPU
	int						Sys_GetNumProcessors();
	template <class T> void	Sys_ByteSwapLEtoCPU(T &v);
	template <class T> void	Sys_ByteSwapBEtoCPU(T &v);
	template <class T> void	Sys_ByteSwapCPUtoLE(T &v);
	template <class T> void	Sys_ByteSwapCPUtoBE(T &v);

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
		CMutex(MutexT hMutex);
		CMutex(const CMutex &);
		~CMutex();

		void	Lock();
		void	Unlock();
		operator MutexT	() const { return m_hMutex; }

	private:
		void operator = (const CMutex &) {}

	private:
		MutexT m_hMutex;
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
		CondT m_hCond;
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
	template<class T> void Sys_ByteSwapLEtoCPU(T &v) { }
	template<class T> void Sys_ByteSwapBEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void Sys_ByteSwapCPUtoLE(T &v) { }
	template<class T> void Sys_ByteSwapCPUtoBE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> void Sys_ByteSwapLEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void Sys_ByteSwapBEtoCPU(T &v) { }
	template<class T> void Sys_ByteSwapCPUtoLE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void Sys_ByteSwapCPUtoBE(T &v) { }
#else
	#error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Macros
#define F_LOCK(x) CLock Lock__(x)

#endif
