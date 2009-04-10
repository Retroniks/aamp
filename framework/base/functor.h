// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: functor.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FUNCTOR
#define FRAMEWORK_FUNCTOR

#include <framework/base/base.h>
#include <framework/base/shared_ptr.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunctor0
	// Description: Abstract functor with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TReturnType = void>
	class TFunctor0
	{
	public:
		virtual ~TFunctor0() { }
		virtual TReturnType operator() () pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunctor1
	// Description: Abstract functor with 1 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TReturnType = void>
	class TFunctor1
	{
	public:
		virtual ~TFunctor1() { }
		virtual TReturnType operator() (TArg0) pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunctor2
	// Description: Abstract functor with 2 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TArg1, typename TReturnType = void>
	class TFunctor2
	{
	public:
		virtual ~TFunctor2() { }
		virtual TReturnType operator() (TArg0, TArg1) pure;
	};
	
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TGlobalFunctor0
	// Description: Global function with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunctor0
	// Description: Member function with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunctor1
	// Description: Member function with 1 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunctor2
	// Description: Member function with 2 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunctorSafe0
	// Description: Member function with 0 arguments
	//				Smart pointer to object for safe use
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TClass, typename TReturnType = void>
	class TMemberFunctorSafe0 : public TFunctor0<TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)();

	public:
		TMemberFunctorSafe0(TWeakPtr<TClass> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() ()
		{
			if (m_Object.IsValidPtr())
				return (*m_Object.Lock().*m_pfnFn)();
			else
				return TReturnType();
		}

	private:
		TWeakPtr<TClass> m_Object;
		MemberFn m_pfnFn;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunctorSafe1
	// Description: Member function with 1 arguments
	//				Smart pointer to object for safe use
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TClass, typename TArg0, typename TReturnType = void>
	class TMemberFunctorSafe1 : public TFunctor1<TArg0, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0);

	public:
		TMemberFunctorSafe1(TWeakPtr<TClass> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn) 
		{
		}

		virtual TReturnType operator() (TArg0 Arg0)
		{
			if (m_Object.IsValidPtr())
				return (*m_Object.Lock().*m_pfnFn)(Arg0);
			else
				return TReturnType();
		}

	private:
		TWeakPtr<TClass> m_Object;
		MemberFn m_pfnFn;
	};
}

// Macros
#define FW_FUNCTOR_MEMBER_0(MemberFn)					new NFramework::TMemberFunctor0< CThisClass >(this, &CThisClass::MemberFn)
#define FW_FUNCTOR_MEMBER_1(MemberFn, Arg0)				new NFramework::TMemberFunctor1< CThisClass, Arg0 >(this, &CThisClass::MemberFn)
#define FW_FUNCTOR_MEMBER_2(MemberFn, Arg0, Arg1)		new NFramework::TMemberFunctor2< CThisClass, Arg0, Arg1 >(this, &CThisClass::MemberFn)

#define FW_FUNCTOR_MEMBER_SAFE_0(MemberFn)				new NFramework::TMemberFunctorSafe0< CThisClass >(m_WeakThis, &CThisClass::MemberFn)
#define FW_FUNCTOR_MEMBER_SAFE_1(MemberFn, Arg0)		new NFramework::TMemberFunctorSafe1< CThisClass, Arg0 >(m_WeakThis.StaticCast<CThisClass>(), &CThisClass::MemberFn)
#define FW_FUNCTOR_MEMBER_SAFE_2(MemberFn, Arg0, Arg1)	new NFramework::TMemberFunctorSafe2< CThisClass, Arg0, Arg1 >(m_WeakThis.StaticCast<CThisClass>(), &CThisClass::MemberFn)

#endif
