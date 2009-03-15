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
		friend bool RTC_IsClass(const CRuntimeClass *pRtti);

		static int32 GetClassId()
		{
			static const int32 Id = GetHash("CRuntimeClass");
			return Id;
		}

	protected:
		virtual bool IsClass(int32 Id) const
		{
			return Id == CRuntimeClass::GetClassId();
		}
	};

	// Functions
	template <typename T>
	bool RTC_IsClass(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->IsClass(T::GetClassId());
	}

	template <typename T>
	T* RTC_Cast(CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsClass<T>(pRTC))
			return (T*)pRTC;

		return 0x0;
	}

	template <typename T>
	const T* RTC_Cast(const CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsClass<T>(pRTC))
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
		static int32			m_nCreators;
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
		static int32 GetClassId()													\
		{																			\
			static const int32 Id = GetHash(#ThisClass);							\
			return Id;																\
		}																			\
	protected:																		\
		virtual bool IsClass(int32 Id) const										\
		{																			\
			if (Id == ThisClass::GetClassId())										\
				return true;														\
			return BaseClass::IsClass(Id);											\
		}																			\

#define FW_RTC_INHERIT2(ThisClass, BaseClass1, BaseClass2)							\
	public:																			\
		static int32 GetClassId()													\
		{																			\
			static const int32 Id = GetHash(#ThisClass);							\
			return Id;																\
		}																			\
	protected:																		\
		virtual bool IsClass(int32 Id) const										\
		{																			\
			if (Id == ThisClass::GetClassId())										\
				return true;														\
			if (BaseClass1::IsClass(Id) || BaseClass2::IsClass(Id))					\
				return true;														\
			return false;															\
		}																			\

#define FW_RTC_REFERENCE(Class)														\
	extern void Reference_##Class();												\
	struct SReference_##Class														\
	{																				\
		SReference_##Class()														\
		{																			\
			Reference_##Class();													\
		}																			\
	} g_Reference_##Class;

#endif
