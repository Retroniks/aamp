// ----------------------------------------------------------------
// File: scoped_ptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SCOPED_PTR
#define FRAMEWORK_SCOPED_PTR

template <typename T>
class ScopedPtr
{
public:
	ScopedPtr(T *p) : m_pPtr(p)		{ }
	~ScopedPtr() 					{ if (m_pPtr) delete m_pPtr; }

	bool IsNull()			const 	{ return m_pPtr == 0x0; }
	bool IsValid()			const 	{ return m_pPtr != 0x0; }
	T* GetPointer() 		const 	{ return m_pPtr; }
	T* operator -> ()		const 	{ return m_pPtr; }

private:
	T* m_pPtr;
};

#endif
