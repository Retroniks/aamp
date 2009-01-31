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
	class CString;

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
		static void*	Create(const CString &ClassName);
		static void		Register(int32 Tag, CreateClassFunc pfnCreateFunc);
		static void		Register(const char *pClassName, CreateClassFunc pfnCreateFunc);
		static int32	GetClassTag(const char *pClassName);

	private:
		static int		m_NumCreators;
		static SCreator	m_Creators[MAX_CREATORS];
	};
}

#define FW_DECLARE_CLASS(Class) \
	typedef Class ThisClass;

#define FW_REGISTER_CLASS(Class) \
	void* CreateClass_##Class() { return new Class; } \
	struct SClassRegister_##Class { \
		SClassRegister_##Class() {  \
		NFramework::CClassFactory::Register(#Class, CreateClass_##Class); \
	} \
	} g_ClassRegister_##Class;

#endif
