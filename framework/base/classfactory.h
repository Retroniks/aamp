// ----------------------------------------------------------------
// File: classfactory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CLASSFACTORY
#define FRAMEWORK_CLASSFACTORY

#include <framework/base/base.h>

namespace NFramework
{
	class CClassFactory
	{
		enum 
		{
			MAX_CREATORS = 512
		};

	public:
		typedef void*(*CreateClassFunc)();

		struct SCreator
		{
			int32 m_Tag;
			CreateClassFunc m_pfnFunc;
		};

	public:
		CClassFactory();
		~CClassFactory();

		static void*	Create(int32 Tag);
		static void*	Create(const char *pClassName);
		static void		Register(int32 Tag, CreateClassFunc pfnCreateFunc);
		static void		Register(const char *pClassName, CreateClassFunc pfnCreateFunc);
		static int32	GetClassTag(const char *pClassName);

	private:
		static int		m_NumCreators;
		static SCreator	m_Creators[MAX_CREATORS];
	};
}

#endif
