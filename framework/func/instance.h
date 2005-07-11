// ----------------------------------------------------------------
// File: instance.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_INSTANCE_
#define _FRAMEWORK_INSTANCE_

#define MACRO_INIT_INSTANCE template <typename T> T TInstancePtr<T>::ms_Instance
#define MACRO_INIT_INSTANCE_PTR template <typename T> T* TInstancePtr<T>::ms_pInstance = 0

//
// NFramework
//
namespace NFramework
{

	//
	// TInstance
	//
	template <typename T>
	class TInstance
	{
	public:
		static T& Instance() { return ms_Instance; }

	private:
		static T ms_Instance;
	};

	//
	// TInstancePtr
	//
	template <typename T>
	class TInstancePtr
	{
	public:
		TInstancePtr() { ms_pInstance = (T*)this; }

		static T& Instance() { return *ms_pInstance; }

	private:
		static T* ms_pInstance;
	};

}

#endif
