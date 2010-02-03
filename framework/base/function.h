// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: function.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FUNCTION
#define FRAMEWORK_FUNCTION

#include <framework/base/base.h>
#include <framework/base/smartptr.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunction0
	// Description: Abstract function with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TReturnType = void>
	class TFunction0
	{
	public:
		virtual ~TFunction0() { }
		virtual TReturnType operator() () pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunction1
	// Description: Abstract function with 1 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TReturnType = void>
	class TFunction1
	{
	public:
		virtual ~TFunction1() { }
		virtual TReturnType operator() (TArg0) pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFunction2
	// Description: Abstract function with 2 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TArg1, typename TReturnType = void>
	class TFunction2
	{
	public:
		virtual ~TFunction2() { }
		virtual TReturnType operator() (TArg0, TArg1) pure;
	};

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TGlobalFunction0
	// Description: Global function with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TReturnType = void>
	class TGlobalFunction0 : public TFunction0<TReturnType>
	{
		typedef TReturnType (*Function)();
	
	public:
		TGlobalFunction0(Function pfnFn) : m_pfnFn(pfnFn)
		{
		}

		virtual TReturnType operator() ()
		{
			return m_pfnFn();
		}
		
	private:
		Function m_pfnFn;
	};

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunction0
	// Description: Member function with 0 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
			return (m_pObject->*m_pfnFn)();
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunction1
	// Description: Member function with 1 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
			return (m_pObject->*m_pfnFn)(Arg0);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunction2
	// Description: Member function with 2 arguments
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
			return (m_pObject->*m_pfnFn)(Arg0, Arg1);
		}

	private:
		TClass* m_pObject;
		MemberFn m_pfnFn;
	};

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TMemberFunction0_Safe
	// Description: Member function with 0 arguments
	//				Smart pointer to object for safe use
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TClass, typename TReturnType = void>
	class TMemberFunction0_Safe : public TFunction0<TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)();

	public:
		TMemberFunction0_Safe(TWeakPtr<TClass> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn) 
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
	// Class:		TMemberFunction1_Safe
	// Description: Member function with 1 arguments
	//				Smart pointer to object for safe use
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TClass, typename TArg0, typename TReturnType = void>
	class TMemberFunction1_Safe : public TFunction1<TArg0, TReturnType>
	{
		typedef TReturnType (TClass::*MemberFn)(TArg0);

	public:
		TMemberFunction1_Safe(TWeakPtr<TClass> Object, MemberFn pfnFn) : m_Object(Object), m_pfnFn(pfnFn) 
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

	// ----------------------------------------------------------------
	// Basic functions

	// delete wrapper
	template <typename T>
	class TDeleteFunction : public TFunction1<T*&>
	{
	public:
		void operator() (T *&pPtr) { delete pPtr; pPtr = 0x0; }
	};

	// delete [] wrapper
	template <typename T>
	class TDeleteArrayFunction : public TFunction1<T*&>
	{
	public:
		void operator() (T *&pPtr) { delete [] pPtr; pPtr = 0x0; }
	};

}

// ----------------------------------------------------------------
// Macros
#define F_MEMBERFUNCTOR0(MemberFn)						FNew NFramework::TMemberFunction0< CThisClass >(this, &CThisClass::MemberFn)
#define F_MEMBERFUNCTOR1(MemberFn, Arg0)				FNew NFramework::TMemberFunction1< CThisClass, Arg0 >(this, &CThisClass::MemberFn)
#define F_MEMBERFUNCTOR2(MemberFn, Arg0, Arg1)			FNew NFramework::TMemberFunction2< CThisClass, Arg0, Arg1 >(this, &CThisClass::MemberFn)

#define F_MEMBERFUNCTOR0_SAFE(MemberFn)					FNew NFramework::TMemberFunction0_Safe< CThisClass >(m_This, &CThisClass::MemberFn)
#define F_MEMBERFUNCTOR1_SAFE(MemberFn, Arg0)			FNew NFramework::TMemberFunction1_Safe< CThisClass, Arg0 >(m_This, &CThisClass::MemberFn)

#endif
