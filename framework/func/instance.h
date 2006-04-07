// ----------------------------------------------------------------
// File: instance.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INSTANCE
#define FRAMEWORK_INSTANCE

#define MACRO_INIT_INSTANCE template <typename T> T NFramework::TInstancePtr<T>::ms_Instance
#define MACRO_INIT_INSTANCE_PTR template <typename T> T* NFramework::TInstancePtr<T>::ms_pInstance = 0

namespace NFramework
{

	//
	// TInstance
	//
	template <typename T>
	class TInstance
	{
	public:
		static T& GetInstance() { return ms_Instance; }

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

		static T& GetInstance() { return *ms_pInstance; }

	private:
		static T* ms_pInstance;
	};

}

#endif
