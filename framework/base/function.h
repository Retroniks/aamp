// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: function.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/adt/smartptr.h>

#include <framework/base/class.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FDelegate1
// Description: Delegate with 0 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TRETURN = void>
class FDelegate0
{
public:
	// Construct empty delegate
	FDelegate0() : m_pObject(0x0), m_pfnInvoke(0x0) { }

	// Invocation
	TRETURN operator () ()
	{
		F_ASSERT2(m_pfnInvoke, "Delegate not constructed");
		return (*m_pfnInvoke)(this);
	}

	// Constructs a delegate invoking a static function
	template <TRETURN (*TFUNCTION)()>
	static FDelegate0<TRETURN> StaticConstruct()
	{
		FDelegate0 Delegate;
		Delegate.m_pObject = 0x0;
		Delegate.m_pfnInvoke = &StaticInvoke<TFUNCTION>;
		return Delegate;
	}

	// Constructs a delegate invoking a class member function
	template <class T, void (T::*TFUNCTION)()>
	static FDelegate0<TRETURN> MemberConstruct(T* pObject)
	{
		FDelegate0 Delegate;
		Delegate.m_pObject = pObject;
		Delegate.m_pfnInvoke = &MemberInvoke<T, TFUNCTION>;
		return Delegate;
	}

	// Constructs a delegate invoking a class member function using a smart reference
	template <class T, void (T::*TFUNCTION)()>
	static FDelegate0<TRETURN> MemberConstruct(const FSharedPtr<T>& Object)
	{
		FDelegate0 Delegate;
		Delegate.m_Object = Object;
		Delegate.m_pfnInvoke = &MemberInvokeSP<T, TFUNCTION>;
		return Delegate;
	}

private:
	template <TRETURN (*TFUNCTION)()>
	static TRETURN StaticInvoke(FDelegate0* pDelegate)
	{
		return TFUNCTION();
	}

	template <class T, TRETURN (T::*TFUNCTION)()>
	static TRETURN MemberInvoke(FDelegate0* pDelegate)
	{
		T* p = static_cast<T*>(pDelegate->m_pObject);
		return (p->*TFUNCTION)();
	}

	template <class T, TRETURN (T::*TFUNCTION)()>
	static TRETURN MemberInvokeSP(FDelegate0* pDelegate)
	{
		FSharedPtr<T> Object = pDelegate->m_Object.Lock();
		if (Object)
			return (Object->*TFUNCTION)();
		else
			return TRETURN();
	}

	// Pointer to object instance
	void* m_pObject;
	// Smart-pointer to object instance
	FWeakPtr<FClass> m_Object;
	// Pointer to invoke function
	TRETURN (*m_pfnInvoke)(FDelegate0*);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFunction0
// Description: Abstract function with 0 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TRETURN = void>
class FFunction0
{
public:
	virtual ~FFunction0() { }
	virtual TRETURN operator() () pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFunction1
// Description: Abstract function with 1 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TPARAM0, typename TRETURN = void>
class FFunction1
{
public:
	virtual ~FFunction1() { }
	virtual TRETURN operator() (TPARAM0) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFunction2
// Description: Abstract function with 2 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TPARAM0, typename TPARAM1, typename TRETURN = void>
class FFunction2
{
public:
	virtual ~FFunction2() { }
	virtual TRETURN operator() (TPARAM0, TPARAM1) pure;
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGlobalFunction0
// Description: Global function with 0 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TRETURN = void>
class FGlobalFunction0 : public FFunction0<TRETURN>
{
	typedef TRETURN (*Function)();

public:
	FGlobalFunction0() : m_pfnFn(0x0) { }

	FGlobalFunction0(Function pfnFn) : m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() ()
	{
		F_ASSERT(m_pfnFn);
		return m_pfnFn();
	}

private:
	Function m_pfnFn;
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction0
// Description: Member function with 0 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TRETURN = void>
class FMemberFunction0 : public FFunction0<TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)();

public:
	FMemberFunction0() : m_pObject(0x0), m_pfnFn(0x0) { }

	FMemberFunction0(TCLASS* pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() ()
	{
		F_ASSERT(m_pObject && m_pfnFn);
		return (m_pObject->*m_pfnFn)();
	}

private:
	TCLASS* m_pObject;
	MemberFn m_pfnFn;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction1
// Description: Member function with 1 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TPARAM0, typename TRETURN = void>
class FMemberFunction1 : public FFunction1<TPARAM0, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TPARAM0);

public:
	FMemberFunction1() : m_pObject(0x0), m_pfnFn(0x0) { }

	FMemberFunction1(TCLASS* pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TPARAM0 Param0)
	{
		F_ASSERT(m_pObject && m_pfnFn);
		return (m_pObject->*m_pfnFn)(Param0);
	}

private:
	TCLASS* m_pObject;
	MemberFn m_pfnFn;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction2
// Description: Member function with 2 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TPARAM0, typename TPARAM1, typename TRETURN = void>
class FMemberFunction2 : public FFunction2<TPARAM0, TPARAM1, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TPARAM0, TPARAM1);

public:
	FMemberFunction2() : m_pObject(0x0), m_pfnFn(0x0) { }

	FMemberFunction2(TCLASS* pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TPARAM0 Param0, TPARAM1 Param1)
	{
		F_ASSERT(m_pObject && m_pfnFn);
		return (m_pObject->*m_pfnFn)(Param0, Param1);
	}

private:
	TCLASS* m_pObject;
	MemberFn m_pfnFn;
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction0_Safe
// Description: Member function with 0 arguments
//				Smart pointer to object for safe use
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TRETURN = void>
class FMemberFunction0_Safe : public FFunction0<TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)();

public:
	FMemberFunction0_Safe() : m_pfnFn(0x0) { }

	FMemberFunction0_Safe(FWeakPtr<TCLASS> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() ()
	{
		FSharedPtr<TCLASS> Object = m_Object.Lock();
		if (Object)
		{
			F_ASSERT(m_pfnFn);
			return (*Object.*m_pfnFn)();
		}
		else
			return TRETURN();
	}

private:
	FWeakPtr<TCLASS> m_Object;
	MemberFn m_pfnFn;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction1_Safe
// Description: Member function with 1 arguments
//				Smart pointer to object for safe use
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TPARAM0, typename TRETURN = void>
class FMemberFunction1_Safe : public FFunction1<TPARAM0, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TPARAM0);

public:
	FMemberFunction1_Safe() : m_pfnFn(0x0) { }

	FMemberFunction1_Safe(FWeakPtr<TCLASS> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TPARAM0 Param0)
	{
		FSharedPtr<TCLASS> Object = m_Object.Lock();
		if (Object)
		{
			F_ASSERT(m_pfnFn);
			return (*Object.*m_pfnFn)(Param0);
		}
		else
			return TRETURN();
	}

private:
	FWeakPtr<TCLASS> m_Object;
	MemberFn m_pfnFn;
};

// ----------------------------------------------------------------
// Basic functions

// delete wrapper
template <typename T>
class FDeleteFunction : public FFunction1<T*&>
{
public:
	void operator() (T *&pPtr) { delete pPtr; pPtr = 0x0; }
};

// delete [] wrapper
template <typename T>
class FDeleteArrayFunction : public FFunction1<T*&>
{
public:
	void operator() (T *&pPtr) { delete [] pPtr; pPtr = 0x0; }
};

// ----------------------------------------------------------------
// Macros
#define F_NEW_MEMBER_FUNCTION_0(MemberFn)					FNew FMemberFunction0< LThisClass >(this, &LThisClass::MemberFn)
#define F_NEW_MEMBER_FUNCTION_1(MemberFn, Param0)			FNew FMemberFunction1< LThisClass, Param0 >(this, &LThisClass::MemberFn)
#define F_NEW_MEMBER_FUNCTION_2(MemberFn, Param0, Param1)	FNew FMemberFunction2< LThisClass, Param0, Param1 >(this, &LThisClass::MemberFn)

#define F_NEW_MEMBER_FUNCTION_0_SAFE(MemberFn)				FNew FMemberFunction0_Safe< LThisClass >(m_This, &LThisClass::MemberFn)
#define F_NEW_MEMBER_FUNCTION_1_SAFE(MemberFn, Param0)		FNew FMemberFunction1_Safe< LThisClass, Param0 >(m_This, &LThisClass::MemberFn)
