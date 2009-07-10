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
	enum
	{
		SYS_MUTEX_INVALID	= 0,
		SYS_THREAD_INVALID	= -1
	};

	// ----------------------------------------------------------------
	// Operating System abstraction
	void	OS_Sleep(fp32 Seconds);
	fp32	OS_GetTime32();
	fp64	OS_GetTime64();
	void	OS_TraceMessage(const char *pFmt, ...);

	// ----------------------------------------------------------------
	// Thread abstraction
	typedef void (*ThreadFunc)(void *);

	int		Thread_Create(ThreadFunc pfnFunc, void *pData = 0x0);
	void	Thread_Destroy(int hThread);
	void	Thread_Wait(int hThread);
	bool	Thread_IsActive(int hThread);
	int		Thread_GetId();

	// ----------------------------------------------------------------
	// Mutex abstraction
	int		Mutex_Create();
	void	Mutex_Destroy(int hMutex);
	void	Mutex_Lock(int hMutex);
	void	Mutex_Unlock(int hMutex);

	// ----------------------------------------------------------------
	// Atomics
	typedef int Atomic;

	void Atomic_Increment(Atomic &);
	void Atomic_Decrement(Atomic &);

	// ----------------------------------------------------------------
	// CPU abstraction
	int						CPU_GetNumProcessors();
	template<class T> void	CPU_ByteSwapLEtoCPU(T &v);
	template<class T> void	CPU_ByteSwapBEtoCPU(T &v);
	template<class T> void	CPU_ByteSwapCPUtoLE(T &v);
	template<class T> void	CPU_ByteSwapCPUtoBE(T &v);

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSignalContext
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSignalContext
	{
	public:
		static TSignal0 ms_AbortSignal;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMutex
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMutex
	{
	public:
		CMutex();
		CMutex(int hMutex);
		CMutex(const CMutex &);
		~CMutex();

		void	Lock();
		void	Unlock();
		int		GetMutexId() const { return m_hMutex; }

	private:
		void operator = (const CMutex &) {}

	private:
		int		m_hMutex;
		bool	m_bOwner;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CScopeMutexLock
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CScopeMutexLock
	{
	public:
		CScopeMutexLock(CMutex Mutex) : m_Mutex(Mutex)	{ m_Mutex.Lock(); }
		~CScopeMutexLock()								{ m_Mutex.Unlock(); }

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

#if defined D_CPU_ENDIAN_LITTLE
	template<class T> void CPU_ByteSwapLEtoCPU(T &v) { }
	template<class T> void CPU_ByteSwapBEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapCPUtoLE(T &v) { }
	template<class T> void CPU_ByteSwapCPUtoBE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
#elif defined D_CPU_ENDIAN_BIG
	template<class T> void CPU_ByteSwapLEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapBEtoCPU(T &v) { }
	template<class T> void CPU_ByteSwapCPUtoLE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapCPUtoBE(T &v) { }
#else
	#error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Macros
#define F_SCOPEMUTEXLOCK(x) CScopeMutexLock ScopeMutexLock(x)

#endif
