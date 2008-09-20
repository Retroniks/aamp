// ----------------------------------------------------------------
// File: signal.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SIGNAL
#define FRAMEWORK_SIGNAL

#include <framework/base/base.h>
#include <framework/base/function.h>

namespace NFramework
{
	template <typename T>
	class TSignalBase
	{
	public:
		TSignalBase()				{ }
		virtual ~TSignalBase()		{ m_Connections.DeleteClear(); }

		void Connect(T* Func)		{ m_Connections.InsertLast(Func); }
		void Disconnect(T* Func)	{ m_Connections.EraseElement(Func); }

	protected:
		TSignalBase(const TSignalBase &) { }
		void operator = (const TSignalBase &) { }

	protected:
		TArray<T*> m_Connections;
	};

	class TSignal0 : public TSignalBase< TFunction0<> >, public TFunction0<>
	{
	public:
		void operator() ()
		{
			for (int i = 0; i < m_Connections.GetSize(); i++)
				(*m_Connections[i])();
		}
	};

	template <typename TArg0>
	class TSignal1 : public TSignalBase< TFunction1<TArg0> >, public TFunction1<TArg0>
	{
	public:
		void operator() (TArg0 Arg0)
		{
			for (int i = 0; i < m_Connections.GetSize(); i++)
				(*m_Connections[i])(Arg0);
		}
	};

	template <typename TArg0, typename TArg1>
	class TSignal2 : public TSignalBase< TFunction2<TArg0, TArg1> >, public TFunction2<TArg0, TArg1>
	{
	public:
		void operator() (TArg0 Arg0, TArg1 Arg1)
		{
			for (int i = 0; i < m_Connections.GetSize(); i++)
				(*m_Connections[i])(Arg0, Arg1);
		}
	};
}

#endif
