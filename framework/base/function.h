// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: function.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/adt/smartptr.h>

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
template <typename TARG0, typename TRETURN = void>
class FFunction1
{
public:
	virtual ~FFunction1() { }
	virtual TRETURN operator() (TARG0) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFunction2
// Description: Abstract function with 2 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TARG0, typename TARG1, typename TRETURN = void>
class FFunction2
{
public:
	virtual ~FFunction2() { }
	virtual TRETURN operator() (TARG0, TARG1) pure;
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
template <typename TCLASS, typename TARG0, typename TRETURN = void>
class FMemberFunction1 : public FFunction1<TARG0, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TARG0);

public:
	FMemberFunction1() : m_pObject(0x0), m_pfnFn(0x0) { }

	FMemberFunction1(TCLASS* pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TARG0 Arg0)
	{
		return (m_pObject->*m_pfnFn)(Arg0);
	}

private:
	TCLASS* m_pObject;
	MemberFn m_pfnFn;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemberFunction2
// Description: Member function with 2 arguments
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TCLASS, typename TARG0, typename TARG1, typename TRETURN = void>
class FMemberFunction2 : public FFunction2<TARG0, TARG1, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TARG0, TARG1);

public:
	FMemberFunction2() : m_pObject(0x0), m_pfnFn(0x0) { }

	FMemberFunction2(TCLASS* pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TARG0 Arg0, TARG1 Arg1)
	{
		return (m_pObject->*m_pfnFn)(Arg0, Arg1);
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
			return (*Object.*m_pfnFn)();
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
template <typename TCLASS, typename TARG0, typename TRETURN = void>
class FMemberFunction1_Safe : public FFunction1<TARG0, TRETURN>
{
	typedef TRETURN (TCLASS::*MemberFn)(TARG0);

public:
	FMemberFunction1_Safe() : m_pfnFn(0x0) { }

	FMemberFunction1_Safe(FWeakPtr<TCLASS> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn)
	{
	}

	virtual TRETURN operator() (TARG0 Arg0)
	{
		FSharedPtr<TCLASS> Object = m_Object.Lock();
		if (Object)
			return (*Object.*m_pfnFn)(Arg0);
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
#define F_NEW_MEMBER_FUNCTION_1(MemberFn, Arg0)				FNew FMemberFunction1< LThisClass, Arg0 >(this, &LThisClass::MemberFn)
#define F_NEW_MEMBER_FUNCTION_2(MemberFn, Arg0, Arg1)		FNew FMemberFunction2< LThisClass, Arg0, Arg1 >(this, &LThisClass::MemberFn)

#define F_NEW_MEMBER_FUNCTION_0_SAFE(MemberFn)				FNew FMemberFunction0_Safe< LThisClass >(m_This, &LThisClass::MemberFn)
#define F_NEW_MEMBER_FUNCTION_1_SAFE(MemberFn, Arg0)		FNew FMemberFunction1_Safe< LThisClass, Arg0 >(m_This, &LThisClass::MemberFn)
