// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: signal.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SIGNAL
#define FRAMEWORK_SIGNAL

#include <framework/base/base.h>
#include <framework/base/array.h>
#include <framework/base/function.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignalBase
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TSignalBase
	{
	public:
		TSignalBase()				{ }
		virtual ~TSignalBase()
		{
			for (int i = 0; i < m_Connections.GetSize(); i++)
				delete m_Connections[i];
		}

		void AddListener(T* pFunc)		{ m_Connections.PushBack(pFunc); }
		void RemoveListener(T* pFunc)	{ m_Connections.RemoveElement(pFunc); }

	protected:
		TSignalBase(const TSignalBase &) { }
		void operator = (const TSignalBase &) { }

	protected:
		TArrayPOD<T*> m_Connections;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSignal0
	// Description: 0 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSignal0 : public TSignalBase< TFunction0<> >, public TFunction0<>
	{
	public:
		void operator() ()
		{
			for (int i = 0; i < TSignalBase< TFunction0<> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunction0<> >::m_Connections[i])();
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignal1
	// Description: 1 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0>
	class TSignal1 : public TSignalBase< TFunction1<TArg0> >, public TFunction1<TArg0>
	{
	public:
		void operator() (TArg0 Arg0)
		{
			for (int i = 0; i < TSignalBase< TFunction1<TArg0> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunction1<TArg0> >::m_Connections[i])(Arg0);
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignal2
	// Description: 2 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TArg1>
	class TSignal2 : public TSignalBase< TFunction2<TArg0, TArg1> >, public TFunction2<TArg0, TArg1>
	{
	public:
		void operator() (TArg0 Arg0, TArg1 Arg1)
		{
			for (int i = 0; i < TSignalBase< TFunction2<TArg0, TArg1> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunction2<TArg0, TArg1> >::m_Connections[i])(Arg0, Arg1);
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignalFunction1
	// Description: Used to connect a signal to another signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0>
	class TSignalFunction1 : public TFunction1<TArg0>
	{
	public:
		TSignalFunction1(TSignal1<TArg0> &Signal) : m_pSignal(&Signal)
		{
		}

		void operator() (TArg0 Arg0)
		{
			(*m_pSignal)(Arg0);
		}

	private:
		TSignal1<TArg0>* m_pSignal;
	};
}

#endif
