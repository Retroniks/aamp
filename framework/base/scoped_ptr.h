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
	template <typename T>
	class TScopedPtr
	{
	public:
		TScopedPtr() : m_pPtr(0x0)		{ }
		TScopedPtr(T *p) : m_pPtr(p)	{ }
		~TScopedPtr() 					{ delete m_pPtr; }

		void Reset(T *p = 0x0)			{ delete m_pPtr; m_pPtr = p; }

		T* Get()		 				{ return m_pPtr; }
		T& operator * ()				{ return *m_pPtr; }
		T* operator -> ()				{ return m_pPtr; }
		const T* Get()		 	const 	{ return m_pPtr; }
		const T& operator * ()	const 	{ return *m_pPtr; }
		const T* operator -> ()	const 	{ return m_pPtr; }
		operator bool()			const	{ return m_pPtr != 0x0; }

	private:
		TScopedPtr(const TScopedPtr<T> &) { }
		TScopedPtr<T>& operator = (const TScopedPtr<T> &w) { return *this; }

		T* m_pPtr;
	};
}

#endif
