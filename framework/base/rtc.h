// ----------------------------------------------------------------
// File: rtc.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CLASSFACTORY
#define FRAMEWORK_CLASSFACTORY

#include <framework/base/base.h>
#include <framework/base/hash.h>

namespace NFramework
{
	class CString;

	// Run-time class
	class CRuntimeClass
	{
	public:
		virtual ~CRuntimeClass() { }

		template <typename T>
		friend bool RTC_IsType(const CRuntimeClass *pRtti);

		static int GetTypeId()
		{
			static const int Id = GetHash("CRuntimeClass");
			return Id;
		}

	protected:
		virtual bool IsType(int Id) const
		{
			return Id == CRuntimeClass::GetTypeId();
		}
	};

	// Functions
	template <typename T>
	bool RTC_IsType(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->IsType(T::GetTypeId());
	}

	template <typename T>
	T* RTC_Cast(CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsType<T>(pRTC))
			return (T*)pRTC;

		return 0x0;
	}

	template <typename T>
	const T* RTC_Cast(const CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsType<T>(pRTC))
			return (const T*)pRTC;

		return 0x0;
	}

	// Run-time class factory
	class CRuntimeClassFactory
	{
		enum 
		{
			MAX_CREATORS = 1024
		};

	public:
		typedef CRuntimeClass* (*CreateClassFunc)();

		struct SCreator
		{
			int32 m_Tag;
			CreateClassFunc m_pfnFunc;
		};

	public:
		CRuntimeClassFactory();
		~CRuntimeClassFactory();

		static CRuntimeClass*	Create(int32 Tag);
		static CRuntimeClass*	Create(const char *pClassName);
		static CRuntimeClass*	Create(const CString &ClassName);
		static void				Register(int32 Tag, CreateClassFunc pfnCreateFunc);
		static void				Register(const char *pClassName, CreateClassFunc pfnCreateFunc);
		static int32			GetClassTag(const char *pClassName);

	private:
		static int				m_nCreators;
		static SCreator			m_pCreators[MAX_CREATORS];
	};
}

// Macros
#define FW_RTC_DECLARE(Class)														\
	typedef Class ThisClass;

#define FW_RTC_REGISTER(Class)														\
	CRuntimeClass* CreateClass_##Class() { return new Class; }						\
	struct SClassRegister_##Class													\
	{																				\
		SClassRegister_##Class()													\
		{																			\
			using namespace NFramework;												\
			CRuntimeClassFactory::Register(#Class, CreateClass_##Class);			\
		}																			\
	} g_ClassRegister_##Class;

#define FW_RTC_INHERIT1(ThisClass, BaseClass)										\
	public:																			\
		static int GetTypeId()														\
		{																			\
			static const int Id = GetHash(#ThisClass);								\
			return Id;																\
		}																			\
	protected:																		\
		virtual bool IsType(int Id) const											\
		{																			\
			if (Id == ThisClass::GetTypeId())										\
				return true;														\
			return BaseClass::IsType(Id);											\
		}																			\

#define FW_RTC_INHERIT2(ThisClass, BaseClass1, BaseClass2)							\
	public:																			\
		static int GetTypeId()														\
		{																			\
			static const int Id = GetHash(#ThisClass);								\
			return Id;																\
		}																			\
	protected:																		\
		virtual bool IsType(int Id) const											\
		{																			\
			if (Id == ThisClass::GetTypeId())										\
				return true;														\
			if (BaseClass1::IsType(Id) || BaseClass2::IsType(Id))					\
				return true;														\
			return false;															\
		}																			\

#endif
