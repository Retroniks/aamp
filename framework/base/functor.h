// ----------------------------------------------------------------
// File: functor.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FUNCTOR
#define FRAMEWORK_FUNCTOR

#include <framework/base/base.h>

namespace NFramework
{
	// 0 arguments
	template <typename TReturnType = void>
	class TFunctor0
	{
	public:
		virtual ~TFunctor0() { }
		virtual TReturnType operator() () pure;
	};

	// 1 argument
	template <typename TArg0, typename TReturnType = void>
	class TFunctor1
	{
	public:
		virtual ~TFunctor1() { }
		virtual TReturnType operator() (TArg0) pure;
	};

	// 2 arguments
	template <typename TArg0, typename TArg1, typename TReturnType = void>
	class TFunctor2
	{
	public:
		virtual ~TFunctor2() { }
		virtual TReturnType operator() (TArg0, TArg1) pure;
	};
	
	// 0 arguments global functor
	template <typename TReturnType = void>
	class TGlobalFunctor0 : public TFunctor0<TReturnType>
	{
		typedef TReturnType (*Function)();
	
	public:
		TGlobalFunctor0(Function pfnFn) : m_pfnFn(pfnFn)
		{
		}

		virtual TReturnType operator() ()
		{
			return m_pfnFn();
		}
		
	private:
		Function m_pfnFn;
	};

	// 0 argument member function
	template <typename TClass, typename TReturnType = void>
	class TMemberFunctor0 : public TFunctor0<TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)();

	public:
		TMemberFunctor0(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() ()
		{
			return (m_pObject->*m_pfnFn)();
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// 1 argument member function
	template <typename TClass, typename TArg0, typename TReturnType = void>
	class TMemberFunctor1 : public TFunctor1<TArg0, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0);

	public:
		TMemberFunctor1(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() (TArg0 Arg0)
		{
			return (m_pObject->*m_pfnFn)(Arg0);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// 2 argument member function
	template <typename TClass, typename TArg0, typename TArg1, typename TReturnType = void>
	class TMemberFunctor2 : public TFunctor2<TArg0, TArg1, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0, TArg1);

	public:
		TMemberFunctor2(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() (TArg0 Arg0, TArg1 Arg1)
		{
			return (m_pObject->*m_pfnFn)(Arg0, Arg1);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};
}

// Macros
#define FW_MEMBER_FUNCTOR0(MemberFn)				new NFramework::TMemberFunctor0< CThisClass >(this, &CThisClass::MemberFn)
#define FW_MEMBER_FUNCTOR1(MemberFn, Arg0)			new NFramework::TMemberFunctor1< CThisClass, Arg0 >(this, &CThisClass::MemberFn)
#define FW_MEMBER_FUNCTOR2(MemberFn, Arg0, Arg1)	new NFramework::TMemberFunctor2< CThisClass, Arg0, Arg1 >(this, &CThisClass::MemberFn)

#endif
