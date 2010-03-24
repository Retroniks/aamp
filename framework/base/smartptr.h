// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: smartptr.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SMARTPTR
#define FRAMEWORK_SMARTPTR

#include "base.h"

namespace NFramework
{
	template <class T> class TWeakPtr;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CReferenceCount
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CReferenceCount
	{
	public:
		CReferenceCount() : m_UseCount(1), m_WeakCount(0) { }

		// Hard reference count
		int16 m_UseCount;
		// Weak reference count
		int16 m_WeakCount;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSharedPtr
	// Description: Reference counted pointer with ownership
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <class T>
	class TSharedPtr
	{
		friend class TWeakPtr<T>;
		template <typename T2> friend class TSharedPtr;

	public:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TSharedPtr() : m_pPtr(0x0), m_pRefCount(0x0)
		{
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE explicit TSharedPtr(T *p) : m_pPtr(p), m_pRefCount(FNew CReferenceCount)
		{
			F_ASSERT(p != 0x0);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE explicit TSharedPtr(T *p, CReferenceCount *pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
		{
			F_ASSERT(m_pPtr && m_pRefCount);
			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->m_UseCount++;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE explicit TSharedPtr(const TWeakPtr<T> &w) : m_pPtr(w.m_pPtr), m_pRefCount(w.m_pRefCount)
		{
			F_ASSERT(m_pPtr && m_pRefCount);
			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->m_UseCount++;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TSharedPtr(const TSharedPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			if (p.IsValidPtr())
			{
				m_pPtr = p.m_pPtr;
				m_pRefCount = p.m_pRefCount;
				m_pRefCount->m_UseCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TSharedPtr
		// Description: Copy-construct with Class checks
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T2>
		F_FORCEINLINE TSharedPtr(const TSharedPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			if (p.m_pPtr && p.m_pRefCount)
			{
				F_ASSERT2(T::RTC_IsClass<T>(p.m_pPtr), "Illegal pointer cast");
				m_pPtr = static_cast<T*>(p.m_pPtr);
				m_pRefCount = p.m_pRefCount;
				m_pRefCount->m_UseCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	~TSharedPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		~TSharedPtr()
		{
			Reset();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Reset
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void Reset(T *pPtr = 0x0)
		{
			if (m_pRefCount)
			{
				F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);

				if (--m_pRefCount->m_UseCount == 0)
				{
					m_pRefCount->m_UseCount = 1;
					F_SAFEDELETE(m_pPtr);
					m_pRefCount->m_UseCount = 0;
				}

				if (m_pRefCount->m_UseCount == 0 && m_pRefCount->m_WeakCount == 0)
					F_SAFEDELETE(m_pRefCount);
			}

			m_pPtr = 0x0;
			m_pRefCount = 0x0;

			if (pPtr != 0x0)
				*this = TSharedPtr<T>(pPtr);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	operator =
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TSharedPtr<T>& operator = (const TSharedPtr<T> &p)
		{
			Reset();

			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;

			if (m_pRefCount)
			{
				F_ASSERT(m_pRefCount->m_UseCount > 0);
				m_pRefCount->m_UseCount++;
			}

			return *this;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetUseCount
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		int GetUseCount() const
		{
			if (m_pPtr == 0x0 || m_pRefCount == 0x0)
				return 0;

			F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);
			return m_pRefCount->m_UseCount;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	StaticCast
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T2>
		TSharedPtr<T2> StaticCast() const
		{
			if (m_pPtr && m_pRefCount && m_pRefCount->m_UseCount > 0)
				return TSharedPtr<T2>(static_cast<T2*>(m_pPtr), m_pRefCount);
			else
				return TSharedPtr<T2>();
		}

		F_FORCEINLINE bool	IsNullPtr()								const	{ return m_pPtr == 0x0 || GetUseCount() == 0; }
		F_FORCEINLINE bool	IsValidPtr()							const	{ return m_pPtr != 0x0 && GetUseCount() > 0; }
		F_FORCEINLINE T* 	GetPtr()								const 	{ return m_pPtr; }
		F_FORCEINLINE T&	operator * ()							const	{ return *m_pPtr; }
		F_FORCEINLINE T* 	operator -> ()							const 	{ return m_pPtr; }
		F_FORCEINLINE bool 	operator <  (const TWeakPtr<T>& o)		const 	{ return m_pPtr < o.m_pPtr; }
		F_FORCEINLINE bool 	operator == (const TWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
		F_FORCEINLINE bool 	operator != (const TWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
		F_FORCEINLINE bool 	operator <  (const TSharedPtr<T>& o)	const 	{ return m_pPtr < o.m_pPtr; }
		F_FORCEINLINE bool 	operator == (const TSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
		F_FORCEINLINE bool 	operator != (const TSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
//		F_FORCEINLINE operator T* ()								const	{ return m_pPtr; }

	private:
		T* m_pPtr;
		CReferenceCount* m_pRefCount;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TWeakPtr
	// Description: Reference counted pointer without ownership
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <class T>
	class TWeakPtr
	{
		friend class TSharedPtr<T>;

	public:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TWeakPtr() : m_pPtr(0x0), m_pRefCount(0x0)
		{
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TWeakPtr(const TWeakPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			if (p.IsValidPtr())
			{
				m_pPtr = p.m_pPtr;
				m_pRefCount = p.m_pRefCount;
				m_pRefCount->m_WeakCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T2>
		F_FORCEINLINE TWeakPtr(const TWeakPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			TSharedPtr<T> p2 = p.Lock();

			if (p2.IsValidPtr())
			{
				m_pPtr = p2.m_pPtr;
				m_pRefCount = p2.m_pRefCount;
				m_pRefCount->m_WeakCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TWeakPtr(const TSharedPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			if (p.IsValidPtr())
			{
				m_pPtr = p.m_pPtr;
				m_pRefCount = p.m_pRefCount;
				m_pRefCount->m_WeakCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T2>
		F_FORCEINLINE TWeakPtr(const TSharedPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
		{
			TSharedPtr<T> p2 = p;

			if (p2.IsValidPtr())
			{
				m_pPtr = p2.m_pPtr;
				m_pRefCount = p2.m_pRefCount;
				m_pRefCount->m_WeakCount++;
			}
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	~TWeakPtr
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		~TWeakPtr()
		{
			Reset();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Reset
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void Reset()
		{
			if (m_pRefCount)
			{
				F_ASSERT(m_pRefCount->m_UseCount >= 0 && m_pRefCount->m_WeakCount > 0);

				if (--m_pRefCount->m_WeakCount == 0 && m_pRefCount->m_UseCount == 0)
					F_SAFEDELETE(m_pRefCount);
			}

			m_pPtr = 0x0;
			m_pRefCount = 0x0;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Lock
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		F_FORCEINLINE TSharedPtr<T> Lock() const
		{
			if (Expired())
				return TSharedPtr<T>();
			else
				return TSharedPtr<T>(*this);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Expired
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool Expired() const
		{
			if (m_pPtr == 0x0 || m_pRefCount == 0x0)
				return true;

			return m_pRefCount->m_UseCount == 0;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	StaticCast
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T2>
		TWeakPtr<T2> StaticCast() const
		{
			return Lock().StaticCast<T2>();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	operator =
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TWeakPtr<T>& operator = (const TWeakPtr<T> &w)
		{
			Reset();

			if (!w.Expired())
			{
				m_pPtr = w.m_pPtr;
				m_pRefCount = w.m_pRefCount;

				F_ASSERT(m_pRefCount->m_UseCount > 0);
				m_pRefCount->m_WeakCount++;
			}

			return *this;
		}

		F_FORCEINLINE bool	IsNullPtr()								const	{ return m_pPtr == 0x0 || Expired(); }
		F_FORCEINLINE bool	IsValidPtr()							const	{ return m_pPtr != 0x0 && !Expired(); }
		F_FORCEINLINE bool	operator == (const TWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && !Expired(); }
		F_FORCEINLINE bool	operator != (const TWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr ||  Expired(); }
		F_FORCEINLINE bool	operator == (const TSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && !Expired(); }
		F_FORCEINLINE bool	operator != (const TSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr ||  Expired(); }

	private:
		T* m_pPtr;
		CReferenceCount* m_pRefCount;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TScopePtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TScopePtr
	{
	public:
		TScopePtr() : m_pPtr(0x0)						{ }
		TScopePtr(T *p) : m_pPtr(p)						{ }
		~TScopePtr() 									{ delete m_pPtr; }

		void Reset(T *p = 0x0)							{ delete m_pPtr; m_pPtr = p; }

		F_FORCEINLINE bool IsNullPtr()			const	{ return m_pPtr == 0x0; }
		F_FORCEINLINE bool IsValidPtr()			const	{ return m_pPtr != 0x0; }

		F_FORCEINLINE T* GetPtr()		 				{ return m_pPtr; }
		F_FORCEINLINE T& operator * ()					{ return *m_pPtr; }
		F_FORCEINLINE T* operator -> ()					{ return m_pPtr; }
		F_FORCEINLINE const T* GetPtr()			const 	{ return m_pPtr; }
		F_FORCEINLINE const T* operator -> ()	const	{ return m_pPtr; }
		F_FORCEINLINE const T& operator * ()	const 	{ return *m_pPtr; }

		F_FORCEINLINE operator T* ()					{ return m_pPtr; }
		F_FORCEINLINE operator const T* ()		const	{ return m_pPtr; }

	private:
		TScopePtr(const TScopePtr<T> &) { }
		TScopePtr<T>& operator = (const TScopePtr<T> &w) { return *this; }

		T* m_pPtr;
	};
}

#endif
