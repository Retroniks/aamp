// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: signal.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/delegate.h>
/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignalBase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FSignalBase
{
public:
	FSignalBase() { }
	virtual ~FSignalBase()
	{
		for (int i = 0; i < m_Connections.GetLength(); i++)
			delete m_Connections[i];
	}

	void AddListener(T* pFunc)		{ m_Connections.PushBack(pFunc); }
	void RemoveListener(T* pFunc)	{ m_Connections.RemoveSwap(pFunc); }

protected:
	FSignalBase(const FSignalBase&) { }
	void operator = (const FSignalBase&) { }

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
		for (int i = 0; i < FSignalBase< FFunction0<> >::m_Connections.GetLength(); i++)
			(*FSignalBase< FFunction0<> >::m_Connections[i])();
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignal1
// Description: 1 argument signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TARG0>
class FSignal1 : public FSignalBase< FFunction1<TARG0> >, public FFunction1<TARG0>
{
public:
	void operator() (TARG0 Arg0)
	{
		for (int i = 0; i < FSignalBase< FFunction1<TARG0> >::m_Connections.GetLength(); i++)
			(*FSignalBase< FFunction1<TARG0> >::m_Connections[i])(Arg0);
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignal2
// Description: 2 argument signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TARG0, typename TARG1>
class FSignal2 : public FSignalBase< FFunction2<TARG0, TARG1> >, public FFunction2<TARG0, TARG1>
{
public:
	void operator() (TARG0 Arg0, TARG1 Arg1)
	{
		for (int i = 0; i < FSignalBase< FFunction2<TARG0, TARG1> >::m_Connections.GetLength(); i++)
			(*FSignalBase< FFunction2<TARG0, TARG1> >::m_Connections[i])(Arg0, Arg1);
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignalFunction1
// Description: Used to connect a signal to another signal
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TARG0>
class FSignalFunction1 : public FFunction1<TARG0>
{
public:
	FSignalFunction1(FSignal1<TARG0>& rSignal) : m_pSignal(&rSignal)
	{
	}

	void operator() (TARG0 Arg0)
	{
		(*m_pSignal)(Arg0);
	}

private:
	FSignal1<TARG0>* m_pSignal;
};
*/