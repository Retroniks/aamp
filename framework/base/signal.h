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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignalBase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FSignalBase
{
public:
	FSignalBase()				{ }
	virtual ~FSignalBase()
	{
		for (int i = 0; i < m_Connections.GetSize(); i++)
			delete m_Connections[i];
	}

	void AddListener(T* pFunc)		{ m_Connections.PushBack(pFunc); }
	void RemoveListener(T* pFunc)	{ m_Connections.RemoveElement(pFunc); }

protected:
	FSignalBase(const FSignalBase &) { }
	void operator = (const FSignalBase &) { }

protected:
	FArrayPOD<T*> m_Connections;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignal0
// Description: 0 argument signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSignal0 : public FSignalBase< FFunction0<> >, public FFunction0<>
{
public:
	void operator() ()
	{
		for (int i = 0; i < FSignalBase< FFunction0<> >::m_Connections.GetSize(); i++)
			(*FSignalBase< FFunction0<> >::m_Connections[i])();
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignal1
// Description: 1 argument signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TArg0>
class FSignal1 : public FSignalBase< FFunction1<TArg0> >, public FFunction1<TArg0>
{
public:
	void operator() (TArg0 Arg0)
	{
		for (int i = 0; i < FSignalBase< FFunction1<TArg0> >::m_Connections.GetSize(); i++)
			(*FSignalBase< FFunction1<TArg0> >::m_Connections[i])(Arg0);
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignal2
// Description: 2 argument signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TArg0, typename TArg1>
class FSignal2 : public FSignalBase< FFunction2<TArg0, TArg1> >, public FFunction2<TArg0, TArg1>
{
public:
	void operator() (TArg0 Arg0, TArg1 Arg1)
	{
		for (int i = 0; i < FSignalBase< FFunction2<TArg0, TArg1> >::m_Connections.GetSize(); i++)
			(*FSignalBase< FFunction2<TArg0, TArg1> >::m_Connections[i])(Arg0, Arg1);
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignalFunction1
// Description: Used to connect a signal to another signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TArg0>
class FSignalFunction1 : public FFunction1<TArg0>
{
public:
	FSignalFunction1(FSignal1<TArg0> &Signal) : m_pSignal(&Signal)
	{
	}

	void operator() (TArg0 Arg0)
	{
		(*m_pSignal)(Arg0);
	}

private:
	FSignal1<TArg0>* m_pSignal;
};

#endif
