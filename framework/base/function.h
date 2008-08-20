// ----------------------------------------------------------------
// File: function.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FUNCTION
#define FRAMEWORK_FUNCTION

#include <framework/base/base.h>

namespace NFramework
{
	// 0 arguments
	template <typename TReturnType = void>
	class TFunction0
	{
	public:
		virtual ~TFunction0() { }
		virtual TReturnType operator() () pure;
	};

	// 1 argument
	template <typename TArg0, typename TReturnType = void>
	class TFunction1
	{
	public:
		virtual ~TFunction1() { }
		virtual TReturnType operator() (TArg0) pure;
	};

	// 2 arguments
	template <typename TArg0, typename TArg1, typename TReturnType = void>
	class TFunction2
	{
	public:
		virtual ~TFunction2() { }
		virtual TReturnType operator() (TArg0, TArg1) pure;
	};

	// 0 arguments member function
	template <typename TClass, typename TReturnType = void>
	class TMemberFunction0 : public TFunction0<TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)();

	public:
		TMemberFunction0(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() ()
		{
			(m_pObject->*m_pfnFn)();
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// 1 arguments member function
	template <typename TClass, typename TArg0, typename TReturnType = void>
	class TMemberFunction1 : public TFunction1<TArg0, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0);

	public:
		TMemberFunction1(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() (TArg0 Arg0)
		{
			(m_pObject->*m_pfnFn)(Arg0);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// 2 arguments member function
	template <typename TClass, typename TArg0, typename TArg1, typename TReturnType = void>
	class TMemberFunction2 : public TFunction2<TArg0, TArg1, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0, TArg1);

	public:
		TMemberFunction2(TClass *pObject, MemberFn pfnFn) : m_pObject(pObject), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() (TArg0 Arg0, TArg1 Arg1)
		{
			(m_pObject->*m_pfnFn)(Arg0, Arg1);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};
}

#endif
