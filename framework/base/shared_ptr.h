// ----------------------------------------------------------------
// File: shared_ptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SHARED_PTR
#define FRAMEWORK_SHARED_PTR

#include "base.h"

namespace NFramework
{
	template <class T> class TWeakPtr;

	//
	// Common shared/weak pointer counter
	//
	class CSharedCount
	{
	public:
		CSharedCount() : m_UseCount(1), m_WeakCount(0) { }

		int m_UseCount;
		int m_WeakCount;	
	};

	//
	// Shared pointer
	//
	template <class T>
	class TSharedPtr
	{
		friend class TWeakPtr<T>;

	public:
		TSharedPtr() : m_pPtr(0x0), m_pCount(0x0)
		{
		}

		explicit TSharedPtr(T *p) : m_pPtr(p), m_pCount(new CSharedCount)
		{
		}

		explicit TSharedPtr(T *p, CSharedCount *pCount) : m_pPtr(p), m_pCount(pCount)
		{
		}

		explicit TSharedPtr(const TWeakPtr<T> &w) : m_pPtr(w.m_pPtr), m_pCount(w.m_pCount)
		{
			if (m_pCount)
				m_pCount->m_UseCount++;
		}

		TSharedPtr(const TSharedPtr<T> &p) : m_pPtr(p.m_pPtr), m_pCount(p.m_pCount)
		{
			if (m_pCount)
				m_pCount->m_UseCount++;
		}

		~TSharedPtr()
		{
			Reset();
		}

		TSharedPtr<T>& operator = (const TSharedPtr<T> &p)
		{
			Reset();

			m_pPtr = p.m_pPtr;
			m_pCount = p.m_pCount;

			if (m_pCount)
				m_pCount->m_UseCount++;

			return *this;
		}

		void Reset()
		{
			if (m_pCount)
			{
				Assert(m_pCount->m_UseCount >= 0 && m_pCount->m_WeakCount >= 0);

				if (--m_pCount->m_UseCount == 0)
				{
					SafeDelete(m_pPtr);

					if (m_pCount->m_WeakCount == 0)
						SafeDelete(m_pCount);
				}
			}

			m_pPtr = 0x0;
			m_pCount = 0x0;
		}

		int GetUseCount() const
		{
			Assert(m_pCount && m_pCount->m_UseCount >= 0 && m_pCount->m_WeakCount >= 0);
			return m_pCount->m_UseCount;
		}

		template <typename T2>
		TSharedPtr<T2> StaticCast() const
		{
			return TSharedPtr<T2>(static_cast<T2*>(m_pPtr), m_pCount);
		}

		T* 			Get()									const 	{ return m_pPtr; }
		T&			operator * ()							const	{ return *m_pPtr; }
		T* 			operator -> ()							const 	{ return m_pPtr; }
		bool 		operator < (const TSharedPtr<T>& o)		const 	{ return m_pPtr < o.m_pPtr; }
		bool 		operator == (const TSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr; }
		bool 		operator != (const TSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr; }
		operator	bool ()									const	{ return m_pPtr != 0x0; }

	private:
		T* m_pPtr;
		CSharedCount* m_pCount;
	};

	//
	// Weak pointer
	//
	template <class T>
	class TWeakPtr
	{
		friend class TSharedPtr<T>;

	public:
		TWeakPtr() : m_pPtr(0x0), m_pCount(0x0)
		{
		}

		TWeakPtr(const TSharedPtr<T> &p) : m_pPtr(p.m_pPtr), m_pCount(p.m_pCount)
		{
			if (m_pCount)
				m_pCount->m_WeakCount++;
		}

		~TWeakPtr()
		{
			Reset();
		}

		TSharedPtr<T> Lock() const
		{
			Assert(!Expired());
			return TSharedPtr<T>(*this);
		}

		TWeakPtr<T>& operator = (const TWeakPtr<T> &w)
		{
			Reset();

			m_pPtr = w.m_pPtr;
			m_pCount = w.m_pCount;

			if (m_pCount)
				m_pCount->m_WeakCount++;

			return *this;
		}

		bool Expired() const
		{
			if (m_pCount == 0x0)
				return true;

			return m_pCount->m_UseCount == 0;
		}

		void Reset()
		{
			if (m_pCount)
			{
				Assert(m_pCount->m_UseCount >= 0 && m_pCount->m_WeakCount >= 0);

				if (--m_pCount->m_WeakCount == 0 && m_pCount->m_UseCount == 0)
					SafeDelete(m_pCount);
			}

			m_pPtr = 0x0;
			m_pCount = 0x0;
		}

		T&			operator * ()							const	{ Assert(!Expired()); return *m_pPtr; }
		T* 			operator -> ()							const 	{ Assert(!Expired()); return m_pPtr; }
		bool 		operator == (const TSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr; }
		bool 		operator != (const TSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr; }
		operator	bool ()									const	{ return m_pPtr != 0x0; }

	private:
		T* m_pPtr;
		CSharedCount* m_pCount;
	};
}

#endif
