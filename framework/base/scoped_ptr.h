// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: scoped_ptr.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SCOPED_PTR
#define FRAMEWORK_SCOPED_PTR

#include "base.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TScopedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TScopedPtr
	{
	public:
		TScopedPtr() : m_pPtr(0x0)		{ }
		TScopedPtr(T *p) : m_pPtr(p)	{ }
		~TScopedPtr() 					{ delete m_pPtr; }

		void Reset(T *p = 0x0)			{ delete m_pPtr; m_pPtr = p; }
		bool IsNullPtr()		const	{ return m_pPtr == 0x0; }
		bool IsValidPtr()		const	{ return m_pPtr != 0x0; }

		T* GetPtr()		 				{ return m_pPtr; }
		T& operator * ()				{ return *m_pPtr; }
		T* operator -> ()				{ return m_pPtr; }
		const T* Get()		 	const 	{ return m_pPtr; }
		const T& operator * ()	const 	{ return *m_pPtr; }
		const T* operator -> ()	const 	{ return m_pPtr; }

	private:
		TScopedPtr(const TScopedPtr<T> &) { }
		TScopedPtr<T>& operator = (const TScopedPtr<T> &w) { return *this; }

		T* m_pPtr;
	};
}

#endif
