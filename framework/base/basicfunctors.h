// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: basicfunctors.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASIC_FUNCTORS
#define FRAMEWORK_BASIC_FUNCTORS

#include <framework/base/functor.h>

namespace NFramework
{
	// delete wrapper
	template <typename T>
	class TDeleteFunctor : public TFunctor1<T&>
	{
	public:
		void operator() (T& pPtr) { delete pPtr; pPtr = 0x0; }
		static TDeleteFunctor<T>& Get() { static TDeleteFunctor<T> f; return f; } 
	};

	// delete [] wrapper
	template <typename T>
	class TDeleteArrayFunctor : public TFunctor1<T&>
	{
	public:
		void operator() (T& pPtr) { delete [] pPtr; pPtr = 0x0; }
		static TDeleteArrayFunctor<T>& Get() { static TDeleteArrayFunctor<T> f; return f; } 
	};
}

#endif
