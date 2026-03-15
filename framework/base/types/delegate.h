// ----------------------------------------------------------------
// File: delegate.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>
#include <framework/base/class.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>

template<typename TSIGNATURE> class FDelegate;
template<typename TSIGNATURE> class FMulticastDelegate;
template<auto TFUNCTION> class FDelegateFactoryImpl;

// ----------------------------------------------------------------
// Class:		FDelegate
// Description: Type-erased delegate for free functions and class member functions
// ----------------------------------------------------------------
template<typename TRETURN, typename... TARGS>
class FDelegate<TRETURN(TARGS...)>
{
	using FInvokeFn = TRETURN(*)(const FDelegate*, TARGS...);

public:
	// Invocation
	TRETURN operator () (TARGS... Args) const
	{
		F_ASSERT_MSG(m_pfnInvoke, "Delegate not constructed");
		return (*m_pfnInvoke)(this, Args...);
	}

	// Constructs a delegate invoking a static function
	template<TRETURN (*TFUNCTION)(TARGS...)>
	static FDelegate StaticConstruct()
	{
		FDelegate D;
		D.m_pfnInvoke = &StaticInvoke<TFUNCTION>;
		return D;
	}

	// Constructs a delegate invoking a class member function
	template<class T, TRETURN (T::*TFUNCTION)(TARGS...)>
	static FDelegate MemberConstruct(T* pObject)
	{
		FDelegate D;
		D.m_pObject = pObject;
		D.m_pfnInvoke = &MemberInvoke<T, TFUNCTION>;
		return D;
	}

	// Constructs a delegate invoking a class member function using a smart reference
	template<class T, TRETURN (T::*TFUNCTION)(TARGS...)>
	static FDelegate MemberConstruct(const FSharedPtr<T>& Object)
	{
		FDelegate D;
		D.m_Object = Object;
		D.m_pfnInvoke = &MemberInvokeSP<T, TFUNCTION>;
		return D;
	}

	// Returns true if the delegate is valid and can be invoked
	bool IsValid() const { return m_pfnInvoke != nullptr; }
	// Compare for equality
	bool operator == (const FDelegate& Other) const = default;
	// Compare for inequality
	bool operator != (const FDelegate& Other) const = default;

private:
	template<TRETURN (*TFUNCTION)(TARGS...)>
	static TRETURN StaticInvoke(const FDelegate* /*pDelegate*/, TARGS... Args)
	{
		return TFUNCTION(Args...);
	}

	template<class T, TRETURN (T::*TFUNCTION)(TARGS...)>
	static TRETURN MemberInvoke(const FDelegate* pDelegate, TARGS... Args)
	{
		T* p = static_cast<T*>(pDelegate->m_pObject);
		return (p->*TFUNCTION)(Args...);
	}

	template<class T, TRETURN (T::*TFUNCTION)(TARGS...)>
	static TRETURN MemberInvokeSP(const FDelegate* pDelegate, TARGS... Args)
	{
		FSharedPtr<T> Object = pDelegate->m_Object.Lock();
		if (Object == nullptr)
		{
			if constexpr (std::is_void_v<TRETURN>)
			{
				// Target expired, but return type is void which is acceptable
				return;
			}
			else
			{
				FLog::Error("Shared delegate target expired, return value undefined");
				F_BREAKPOINT;
			}
		}

		return (Object->*TFUNCTION)(Args...);
	}

	// Pointer to object instance
	void* m_pObject = nullptr;
	// Smart-pointer to FClass instance
	FWeakPtr<FClass> m_Object;
	// Pointer to invoke function
	FInvokeFn m_pfnInvoke = nullptr;
};

// ----------------------------------------------------------------
// Class:		FMulticastDelegate
// Description: Array of void delegates
// ----------------------------------------------------------------
template<typename... TARGS>
class FMulticastDelegate<void(TARGS...)>
{
public:
	// Invocation
	void operator () (TARGS... Args) const
	{
		const auto Delegates = m_Delegates;
		for (const auto& Delegate : Delegates)
			Delegate(Args...);
	}

	// Add a delegate to the invocation list
	void operator += (const FDelegate<void(TARGS...)>& Delegate)
	{
		m_Delegates.PushBack(Delegate);
	}

	// Remove a delegate from the invocation list
	void operator -= (const FDelegate<void(TARGS...)>& Delegate)
	{
		m_Delegates.Remove(Delegate);
	}

private:
	FArray<FDelegate<void(TARGS...)>> m_Delegates;
};

// ----------------------------------------------------------------
// Class:		FDelegateFactory
// Description:	Helper class for creating delegates
// ----------------------------------------------------------------
class FDelegateFactory
{
public:
	// Creates a delegate from a member function and raw object pointer
	template<auto TFUNCTION, class T>
	static auto Create(T* pObject)
	{
		return FDelegateFactoryImpl<TFUNCTION>::Create(pObject);
	}

	// Creates a delegate from a member function and shared object pointer
	template<auto TFUNCTION, class T>
	static auto Create(const FSharedPtr<T>& Object)
	{
		return FDelegateFactoryImpl<TFUNCTION>::Create(Object);
	}

	// Creates a delegate from a static or free function
	template<auto TFUNCTION>
	static auto Create()
	{
		return FDelegateFactoryImpl<TFUNCTION>::Create();
	}
};

// ----------------------------------------------------------------
// Class:		FDelegateFactoryImpl
// Description:	Non-const member function specialization
// ----------------------------------------------------------------
template<typename T, typename TRETURN, typename... TARGS, TRETURN (T::*TMETHOD)(TARGS...)>
class FDelegateFactoryImpl<TMETHOD>
{
public:
	using FDelegateType = FDelegate<TRETURN(TARGS...)>;

	// Creates a delegate from a member function and raw object pointer
	static FDelegateType Create(T* pObject)
	{
		return FDelegateType::template MemberConstruct<T, TMETHOD>(pObject);
	}

	// Creates a delegate from a member function and shared object pointer
	static FDelegateType Create(const FSharedPtr<T>& Object)
	{
		return FDelegateType::template MemberConstruct<T, TMETHOD>(Object);
	}
};

// ----------------------------------------------------------------
// Class:		FDelegateFactoryImpl
// Description:	Static / free function specialization
// ----------------------------------------------------------------
template<typename TRETURN, typename... TARGS, TRETURN (*TFUNCTION)(TARGS...)>
class FDelegateFactoryImpl<TFUNCTION>
{
public:
	using FDelegateType = FDelegate<TRETURN(TARGS...)>;

	// Creates a delegate from a static or free function
	static FDelegateType Create()
	{
		return FDelegateType::template StaticConstruct<TFUNCTION>();
	}
};
