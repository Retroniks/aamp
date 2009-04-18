// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rtc.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CLASSFACTORY
#define FRAMEWORK_CLASSFACTORY

#include <framework/base/base.h>
#include <framework/base/hash.h>

namespace NFramework
{
	class CString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRuntimeClass
	// Description: Run-time class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRuntimeClass
	{
		template <typename T>
		friend bool RTC_IsClass(const CRuntimeClass *pRtti);

	public:
		virtual ~CRuntimeClass() { }
		virtual const char* GetClassName() const { return "CRuntimeClass"; }
		
		static int32 GetClassHash()
		{
			static int32 Hash = GetHash("CRuntimeClass");
			return Hash;
		}

	protected:
		virtual bool IsClass(int32 Hash) const
		{
			return Hash == CRuntimeClass::GetClassHash();
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRuntimeClassFactory
	// Description: Run-time class factory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRuntimeClassFactory
	{
		enum 
		{
			MAX_CLASSES			= 1024
		};

	public:
		typedef CRuntimeClass*	(*CreateClassFunc)();

		struct SClassProxy
		{
			int32				m_Hash;
			CreateClassFunc		m_pfnCreate;
		};

	public:
		CRuntimeClassFactory();
		~CRuntimeClassFactory();

		static CRuntimeClass*	Create(int32 Hash);
		static CRuntimeClass*	Create(const char *pClassName);
		static CRuntimeClass*	Create(const CString &ClassName);
		static void				Register(int32 Hash, CreateClassFunc pfnCreateFunc);
		static void				Register(const char *pClassName, CreateClassFunc pfnCreateFunc);
		static int32			GetClassHash(const char *pClassName);

	private:
		static int32			m_nCreators;
		static SClassProxy		m_pClasses[MAX_CLASSES];
	};

	//
	// Functions
	//
	template <typename T>
	bool RTC_IsClass(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->IsClass(T::GetClassHash());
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
}

//
// Macros
//
#define F_RTC_DECLARE(Class, BaseClass)												\
	public:																			\
		typedef Class CThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		static int32 GetClassHash()													\
		{																			\
			static int32 Hash = GetHash(#Class);									\
			return Hash;															\
		}																			\
	protected:																		\
		virtual bool IsClass(int32 Hash) const										\
		{																			\
			if (Hash == CThisClass::GetClassHash())									\
				return true;														\
			return BaseClass::IsClass(Hash);										\
		}																			\
	private:

#define F_RTC_DECLARE_MUTIPLE(Class, BaseClass1, BaseClass2)						\
	public:																			\
		typedef Class CThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		static int32 GetClassHash()													\
		{																			\
			static int32 Hash = GetHash(#Class);									\
			return Hash;															\
		}																			\
	protected:																		\
		virtual bool IsClass(int32 Hash) const										\
		{																			\
			if (Hash == CThisClass::GetClassHash())									\
				return true;														\
			if (BaseClass1::IsClass(Hash) || BaseClass2::IsClass(Hash))				\
				return true;														\
			return false;															\
		}																			\
	private:

#define F_RTC_CREATE(Class)															\
	NFramework::CRuntimeClassFactory::Create(Class);

#define F_RTC_REGISTER(Class)														\
	CRuntimeClass* RTC_Create_##Class() { return new Class::CThisClass; }			\
	struct SRTC_Register_##Class													\
	{																				\
		SRTC_Register_##Class()														\
		{																			\
			using namespace NFramework;												\
			CRuntimeClassFactory::Register(#Class, RTC_Create_##Class);				\
		}																			\
	} g_RTC_Register_##Class;

#define F_RTC_REFERENCE(Class)														\
	extern void RTC_Reference_##Class();											\
	struct SRTC_Reference_##Class													\
	{																				\
		SRTC_Reference_##Class()													\
		{																			\
			RTC_Reference_##Class();												\
		}																			\
	} g_RTC_Reference_##Class;

#define F_RTC_TYPEHASH(Type)														\
	NFramework::GetHash(#Type)

#endif
