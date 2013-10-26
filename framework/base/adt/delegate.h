// ----------------------------------------------------------------
// File: delegate.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>

// ----------------------------------------------------------------
// Class:		FDelegate0
// Description: Delegate without any parameters
// ----------------------------------------------------------------
template <typename TRETURN = void>
class FDelegate0
{
	typedef FDelegate0 LThisClass;

public:
	// Construct empty delegate
	FDelegate0() : m_pObject(nullptr), m_pfnInvoke(nullptr) { }
	// Invocation
	TRETURN operator () () const
	{
		F_ASSERT2(m_pfnInvoke, "Delegate not constructed");
		return (*m_pfnInvoke)(this);
	}
	// Constructs a delegate invoking a static function
	template <TRETURN (*TFUNCTION)()>
	static LThisClass StaticConstruct()
	{
		LThisClass Delegate;
		Delegate.m_pObject = nullptr;
		Delegate.m_pfnInvoke = &StaticInvoke<TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function
	template <class T, TRETURN (T::*TFUNCTION)()>
	static LThisClass MemberConstruct(T* pObject)
	{
		LThisClass Delegate;
		Delegate.m_pObject = pObject;
		Delegate.m_pfnInvoke = &MemberInvoke<T, TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function using a smart reference
	template <class T, TRETURN (T::*TFUNCTION)()>
	static LThisClass MemberConstruct(const FSharedPtr<T>& Object)
	{
		LThisClass Delegate;
		Delegate.m_Object = Object;
		Delegate.m_pfnInvoke = &MemberInvokeSP<T, TFUNCTION>;
		return Delegate;
	}
	// Returns true if constructed, otherwise false
	operator bool () const { return m_pfnInvoke != nullptr; }

private:
	template <TRETURN (*TFUNCTION)()>
	static TRETURN StaticInvoke(const LThisClass* pDelegate)
	{
		return TFUNCTION();
	}
	template <class T, TRETURN (T::*TFUNCTION)()>
	static TRETURN MemberInvoke(const LThisClass* pDelegate)
	{
		T* p = static_cast<T*>(pDelegate->m_pObject);
		return (p->*TFUNCTION)();
	}
	template <class T, TRETURN (T::*TFUNCTION)()>
	static TRETURN MemberInvokeSP(const LThisClass* pDelegate)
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
	TRETURN (*m_pfnInvoke)(const LThisClass*);
};

// ----------------------------------------------------------------
// Class:		FDelegate1
// Description: Delegate with one parameter
// ----------------------------------------------------------------
template <typename TPARAM0, typename TRETURN = void>
class FDelegate1
{
	typedef FDelegate1 LThisClass;

public:
	// Construct empty delegate
	FDelegate1() : m_pObject(nullptr), m_pfnInvoke(nullptr) { }
	// Invocation
	TRETURN operator () (TPARAM0 Param0) const
	{
		F_ASSERT2(m_pfnInvoke, "Delegate not constructed");
		return (*m_pfnInvoke)(this, Param0);
	}
	// Constructs a delegate invoking a static function
	template <TRETURN (*TFUNCTION)(TPARAM0)>
	static LThisClass StaticConstruct()
	{
		LThisClass Delegate;
		Delegate.m_pObject = nullptr;
		Delegate.m_pfnInvoke = &StaticInvoke<TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0)>
	static LThisClass MemberConstruct(T* pObject)
	{
		LThisClass Delegate;
		Delegate.m_pObject = pObject;
		Delegate.m_pfnInvoke = &MemberInvoke<T, TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function using a smart reference
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0)>
	static LThisClass MemberConstruct(const FSharedPtr<T>& Object)
	{
		LThisClass Delegate;
		Delegate.m_Object = Object;
		Delegate.m_pfnInvoke = &MemberInvokeSP<T, TFUNCTION>;
		return Delegate;
	}
	// Returns true if constructed, otherwise false
	operator bool () const { return m_pfnInvoke != nullptr; }

private:
	template <TRETURN (*TFUNCTION)(TPARAM0)>
	static TRETURN StaticInvoke(const LThisClass* pDelegate, TPARAM0 Param0)
	{
		return TFUNCTION(Param0);
	}
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0)>
	static TRETURN MemberInvoke(const LThisClass* pDelegate, TPARAM0 Param0)
	{
		T* p = static_cast<T*>(pDelegate->m_pObject);
		return (p->*TFUNCTION)(Param0);
	}
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0)>
	static TRETURN MemberInvokeSP(const LThisClass* pDelegate, TPARAM0 Param0)
	{
		FSharedPtr<T> Object = pDelegate->m_Object.Lock();
		if (Object)
			return (Object->*TFUNCTION)(Param0);
		else
			return TRETURN();
	}

	// Pointer to object instance
	void* m_pObject;
	// Smart-pointer to object instance
	FWeakPtr<FClass> m_Object;
	// Pointer to invoke function
	TRETURN (*m_pfnInvoke)(const LThisClass*, TPARAM0);
};

// ----------------------------------------------------------------
// Class:		FDelegate2
// Description: Delegate with two parameters
// ----------------------------------------------------------------
template <typename TPARAM0, typename TPARAM1, typename TRETURN = void>
class FDelegate2
{
	typedef FDelegate2 LThisClass;

public:
	// Construct empty delegate
	FDelegate2() : m_pObject(nullptr), m_pfnInvoke(nullptr) { }
	// Invocation
	TRETURN operator () (TPARAM0 Param0, TPARAM1 Param1) const
	{
		F_ASSERT2(m_pfnInvoke, "Delegate not constructed");
		return (*m_pfnInvoke)(this, Param0, Param1);
	}
	// Constructs a delegate invoking a static function
	template <TRETURN (*TFUNCTION)(TPARAM0, TPARAM1)>
	static LThisClass StaticConstruct()
	{
		LThisClass Delegate;
		Delegate.m_pObject = nullptr;
		Delegate.m_pfnInvoke = &StaticInvoke<TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0, TPARAM1)>
	static LThisClass MemberConstruct(T* pObject)
	{
		LThisClass Delegate;
		Delegate.m_pObject = pObject;
		Delegate.m_pfnInvoke = &MemberInvoke<T, TFUNCTION>;
		return Delegate;
	}
	// Constructs a delegate invoking a class member function using a smart reference
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0, TPARAM1)>
	static LThisClass MemberConstruct(const FSharedPtr<T>& Object)
	{
		LThisClass Delegate;
		Delegate.m_Object = Object;
		Delegate.m_pfnInvoke = &MemberInvokeSP<T, TFUNCTION>;
		return Delegate;
	}
	// Returns true if constructed, otherwise false
	operator bool () const { return m_pfnInvoke != nullptr; }

private:
	template <TRETURN (*TFUNCTION)(TPARAM0, TPARAM1)>
	static TRETURN StaticInvoke(const LThisClass* pDelegate, TPARAM0 Param0, TPARAM1 Param1)
	{
		return TFUNCTION(Param0, Param1);
	}
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0, TPARAM1)>
	static TRETURN MemberInvoke(const LThisClass* pDelegate, TPARAM0 Param0, TPARAM1 Param1)
	{
		T* p = static_cast<T*>(pDelegate->m_pObject);
		return (p->*TFUNCTION)(Param0, Param1);
	}
	template <class T, TRETURN (T::*TFUNCTION)(TPARAM0, TPARAM1)>
	static TRETURN MemberInvokeSP(const LThisClass* pDelegate, TPARAM0 Param0, TPARAM1 Param1)
	{
		FSharedPtr<T> Object = pDelegate->m_Object.Lock();
		if (Object)
			return (Object->*TFUNCTION)(Param0, Param1);
		else
			return TRETURN();
	}

	// Pointer to object instance
	void* m_pObject;
	// Smart-pointer to FClass instance
	FWeakPtr<FClass> m_Object;
	// Pointer to invoke function
	TRETURN (*m_pfnInvoke)(const LThisClass*, TPARAM0, TPARAM1);
};

// ----------------------------------------------------------------
// Class:		FDelegateUtil
// Description: N/A
// ----------------------------------------------------------------
class FDelegateUtil
{
public:
	// Returns a delegate that calls FDelete to free memory
	template <typename T>
	static FDelegate1<T*> Delete()
	{
		return FDelegate1<T*>::template StaticConstruct<DeleteWrapper>();
	}

	// Calls a delegate for each element in an array
	template <typename T, bool TMEMCOPY, typename T2>
	static void ForEach(FArray<T, TMEMCOPY>& rArray, const FDelegate1<T2>& Delegate)
	{
		const int nLength = rArray.GetLength();
		for (int i = 0; i < nLength; i++)
			Delegate(rArray[i]);
	}

private:
	// Wrapper function for FDelete
	template <typename T> static void DeleteWrapper(T* pPtr) { FDelete pPtr; }
};
