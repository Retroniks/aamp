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

	typedef TWeakPtr<CRuntimeClass> CRuntimeClassWPtr;
	typedef TSharedPtr<CRuntimeClass> CRuntimeClassSPtr;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRuntimeClass
	// Description: Provides run-time type information and dynamic
	//				creation through a class factory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRuntimeClass
	{
		template <typename T> friend bool RTC_IsClass(const CRuntimeClass *);
		template <typename T> friend bool RTC_IsClass(const CRuntimeClassSPtr &);

	public:
		virtual ~CRuntimeClass() { }
		virtual const char* GetClassName() const { return "CRuntimeClass"; }
		
		static int32 GetClassHash()
		{
			static int32 Hash = Hash32("CRuntimeClass");
			return Hash;
		}

		CRuntimeClassWPtr m_WeakThis;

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
		static CRuntimeClassSPtr	Create(int32 Hash);
		static CRuntimeClassSPtr	Create(const char *pClassName);
		static CRuntimeClassSPtr	Create(const CString &ClassName);
		static void					Register(int32 Hash, CreateClassFunc pfnCreateFunc);
		static void					Register(const char *pClassName, CreateClassFunc pfnCreateFunc);
		static int32				GetClassHash(const char *pClassName);

	private:
		static int32				m_nCreators;
		static SClassProxy			m_pClasses[MAX_CLASSES];
	};

	// ----------------------------------------------------------------
	// Functions
	//
	template <typename T>
	bool RTC_IsClass(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->IsClass(T::GetClassHash());
	}

	template <typename T>
	bool RTC_IsClass(const CRuntimeClassSPtr &RTC)
	{
		return RTC.IsValidPtr() && RTC->IsClass(T::GetClassHash());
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
	TSharedPtr<T> RTC_Cast(const CRuntimeClassSPtr &RTC)
	{
		if (RTC.IsValidPtr() && RTC_IsClass<T>(RTC))
			return RTC.StaticCast<T>();

		return TSharedPtr<T>();
	}
}

// ----------------------------------------------------------------
// Macros
//
#define F_RTC_DECLARE(Class, BaseClass)												\
	public:																			\
		typedef Class CThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		static int32 GetClassHash()													\
		{																			\
			static int32 Hash = Hash32(#Class);										\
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
			static int32 Hash = Hash32(#Class);										\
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

#define F_RTC_CREATERAW(Class)														\
	NFramework::CRuntimeClassFactory::CreateRaw(Class);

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
