// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: signal.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SIGNAL
#define FRAMEWORK_SIGNAL

#include <framework/base/base.h>
#include <framework/base/podarray.h>
#include <framework/base/functor.h>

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

		void Connect(T* pFunc)		{ m_Connections.PushBack(pFunc); }
		void Disconnect(T* pFunc)	{ m_Connections.RemoveElement(pFunc); }

	protected:
		TSignalBase(const TSignalBase &) { }
		void operator = (const TSignalBase &) { }

	protected:
		TPodArray<T*> m_Connections;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignal0
	// Description: 0 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class TSignal0 : public TSignalBase< TFunctor0<> >, public TFunctor0<>
	{
	public:
		void operator() ()
		{
			for (int i = 0; i < TSignalBase< TFunctor0<> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunctor0<> >::m_Connections[i])();
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignal1
	// Description: 1 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0>
	class TSignal1 : public TSignalBase< TFunctor1<TArg0> >, public TFunctor1<TArg0>
	{
	public:
		void operator() (TArg0 Arg0)
		{
			for (int i = 0; i < TSignalBase< TFunctor1<TArg0> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunctor1<TArg0> >::m_Connections[i])(Arg0);
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignal2
	// Description: 2 argument signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0, typename TArg1>
	class TSignal2 : public TSignalBase< TFunctor2<TArg0, TArg1> >, public TFunctor2<TArg0, TArg1>
	{
	public:
		void operator() (TArg0 Arg0, TArg1 Arg1)
		{
			for (int i = 0; i < TSignalBase< TFunctor2<TArg0, TArg1> >::m_Connections.GetSize(); i++)
				(*TSignalBase< TFunctor2<TArg0, TArg1> >::m_Connections[i])(Arg0, Arg1);
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSignalFunctor1
	// Description: Used to connect a signal to another signal
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TArg0>
	class TSignalFunctor1 : public TFunctor1<TArg0>
	{
	public:
		TSignalFunctor1(TSignal1<TArg0> &Signal) : m_pSignal(&Signal)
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
