// ----------------------------------------------------------------
// File: singleton.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INSTANCE
#define FRAMEWORK_INSTANCE

#define MACRO_INIT_INSTANCE_PTR template <typename T> T* NFramework::TSingletonPtr<T>::ms_pInstance = 0

namespace NFramework
{

	//
	// TSingleton
	//
	template <typename T>
	class TSingleton
	{
	public:
		static T& GetInstance() { static T Instance; return Instance; }
	};

	//
	// TSingletonPtr
	//
	template <typename T>
	class TSingletonPtr
	{
	public:
		TSingletonPtr() { ms_pInstance = (T*)this; }

		static T& GetInstance() { return *ms_pInstance; }

	private:
		static T* ms_pInstance;
	};

}

#endif
