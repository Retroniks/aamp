// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rtc.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RTC
#define FRAMEWORK_RTC

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/shared_ptr.h>

namespace NFramework
{
	class CString;
	class CRuntimeClass;

	typedef TWeakPtr<CRuntimeClass> CRuntimeClassWP;
	typedef TSharedPtr<CRuntimeClass> CRuntimeClassSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRuntimeClass
	// Description: Provides run-time type information and dynamic
	//				creation through a class factory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRuntimeClass
	{
	public:
		virtual ~CRuntimeClass() { }
		virtual const char* RTC_GetClassName() const { return "CRuntimeClass"; }
		
		static int32 RTC_GetClassHash()
		{
			static int32 Hash = Hash32("CRuntimeClass");
			return Hash;
		}

		virtual bool RTC_IsClassHash(int32 Hash) const
		{
			return Hash == CRuntimeClass::RTC_GetClassHash();
		}

		CRuntimeClassWP m_This;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRuntimeClassFactory
	// Description: Run-time class factory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRuntimeClassFactory
	{
		enum 
		{
			MAX_CLASSES				= 1024
		};

	public:
		typedef CRuntimeClass*		(*CreateClassFunc)();

		struct SClassProxy
		{
			int32					m_Hash;
			CreateClassFunc			m_pfnCreate;
		};

	public:
		CRuntimeClassFactory();
		~CRuntimeClassFactory();

		static CRuntimeClass*		CreateRaw(int32 Hash);
		static CRuntimeClass*		CreateRaw(const char *pClassName);
		static CRuntimeClass*		CreateRaw(const CString &ClassName);
		static CRuntimeClassSP		Create(int32 Hash);
		static CRuntimeClassSP		Create(const char *pClassName);
		static CRuntimeClassSP		Create(const CString &ClassName);

		template <typename T>
		static TSharedPtr<T>		Create();


		static void					Register(int32 Hash, CreateClassFunc pfnCreateFunc);
		static void					Register(const char *pClassName, CreateClassFunc pfnCreateFunc);

		static int32				GetClassHash(const char *pClassName);

	private:
		static int32				m_nCreators;
		static SClassProxy			m_pClasses[MAX_CLASSES];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		Create
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> CRuntimeClassFactory::Create()
	{
		CRuntimeClass *pRTC = new T;
		CRuntimeClassSP RTC(pRTC);

		RTC->m_This = RTC;
		return RTC.StaticCast<T>();
	}

	// ----------------------------------------------------------------
	// Functions
	//
	template <typename T>
	bool RTC_IsClass(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->RTC_IsClassHash(T::RTC_GetClassHash());
	}

	template <typename T>
	bool RTC_IsClass(const CRuntimeClassSP &RTC)
	{
		return RTC.IsValidPtr() && RTC->RTC_IsClassHash(T::RTC_GetClassHash());
	}

	template <typename T>
	T* RTC_Cast(CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsClass<T>(pRTC))
			return static_cast<T*>(pRTC);

		return 0x0;
	}

	template <typename T>
	const T* RTC_Cast(const CRuntimeClass *pRTC)
	{
		if (pRTC && RTC_IsClass<T>(pRTC))
			return static_cast<const T*>(pRTC);

		return 0x0;
	}

	template <typename T>
	TSharedPtr<T> RTC_Cast(const CRuntimeClassSP &RTC)
	{
		if (RTC.IsValidPtr() && RTC_IsClass<T>(RTC))
			return RTC.StaticCast<T>();

		return TSharedPtr<T>();
	}
}

// ----------------------------------------------------------------
// Macros
//

// Declare runtime class with single inheritance
#define F_RTC_DECLARE(Class, BaseClass)												\
	public:																			\
		typedef Class CThisClass;													\
		const char* RTC_GetClassName() const { return #Class; }						\
		static int32 RTC_GetClassHash()												\
		{																			\
			static int32 Hash = Hash32(#Class);										\
			return Hash;															\
		}																			\
	protected:																		\
		virtual bool RTC_IsClassHash(int32 Hash) const								\
		{																			\
			if (Hash == CThisClass::RTC_GetClassHash())								\
				return true;														\
			return BaseClass::RTC_IsClassHash(Hash);								\
		}																			\
	private:

// Declare runtime class with double inheritance
#define F_RTC_DECLARE_MUTIPLE(Class, BaseClass1, BaseClass2)						\
	public:																			\
		typedef Class CThisClass;													\
		const char* RTC_GetClassName() const { return #Class; }						\
		static int32 RTC_GetClassHash()												\
		{																			\
			static int32 Hash = Hash32(#Class);										\
			return Hash;															\
		}																			\
	protected:																		\
		virtual bool RTC_IsClassHash(int32 Hash) const								\
		{																			\
			if (Hash == CThisClass::RTC_GetClassHash())								\
				return true;														\
			return	BaseClass1::RTC_IsClassHash(Hash) ||							\
					BaseClass2::RTC_IsClassHash(Hash);								\
		}																			\
	private:

// Returns a smart ptr to a new runtime class created from hash/string
#define F_RTC_CREATE(Class)															\
	NFramework::CRuntimeClassFactory::Create(Class);

// Returns a raw ptr to a new runtime class created from hash/string
#define F_RTC_CREATERAW(Class)														\
	NFramework::CRuntimeClassFactory::CreateRaw(Class);

// Returns a smart ptr to a new runtime class created from class type
// TODO: Better name?
#define F_RTC_CREATE2(Class)														\
	NFramework::CRuntimeClassFactory::Create<Class>();

// Register a runtime class in the factory
#define F_RTC_REGISTER(Class)														\
	CRuntimeClass* RTC_Create_##Class() { return new Class::CThisClass; }			\
	void RTC_Reference_##Class() { Class *pInstance = 0x0; }						\
	struct SRTC_Register_##Class													\
	{																				\
		SRTC_Register_##Class()														\
		{																			\
			using namespace NFramework;												\
			CRuntimeClassFactory::Register(#Class, RTC_Create_##Class);				\
		}																			\
	} g_RTC_Register_##Class;

// Make sure that the class is not stripped by the optimizer
#define F_RTC_LINK(Class)															\
	extern void RTC_Reference_##Class();											\
	struct SRTC_Reference_##Class													\
	{																				\
		SRTC_Reference_##Class()													\
		{																			\
			RTC_Reference_##Class();												\
		}																			\
	} g_RTC_Reference_##Class;

#define F_RTC_TYPEHASH(Type)														\
	NFramework::Hash32(#Type)

#endif
