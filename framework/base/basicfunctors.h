// ----------------------------------------------------------------
// File: basicfunctors.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
		void operator() (T& pPtr) { delete pPtr; }
	};

	// delete [] wrapper
	template <typename T>
	class TDeleteArrayFunctor : public TFunctor1<T&>
	{
	public:
		void operator() (T& pPtr) { delete [] pPtr; }
	};
}

#endif
