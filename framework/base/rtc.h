// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rtc.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RTC
#define FRAMEWORK_RTC

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/smartptr.h>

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

		// Returns the class name
		virtual const char* GetClassName() const
		{
			return "CRuntimeClass";
		}

		// Returns the hash value of the class name
		virtual int32 GetClassHash() const
		{
			return CRuntimeClass::s_GetClassHash();
		}

		// Returns true if the specified class is the same or a base class
		virtual bool IsClass(int32 OtherClassHash) const
		{
			return OtherClassHash == CRuntimeClass::s_GetClassHash();
		}

		// Returns the hash value of the class name
		static int32 s_GetClassHash()
		{
			static int32 Hash = Hash32("CRuntimeClass");
			return Hash;
		}

		// Smart pointer to 'this'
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
			// Maximum number of registered classes
			MAX_CLASSES = 512
		};

	public:
		typedef CRuntimeClass* (*CreateClassFunc)();

		struct SClass
		{
			int32 m_Hash;
			CreateClassFunc m_pfnCreate;
		};

	public:
		CRuntimeClassFactory();
		~CRuntimeClassFactory();

		// Returns a raw pointer to a runtime class created from from hash
		static CRuntimeClass* CreateRaw(int32 Hash);
		// Returns a raw pointer to a runtime class created from from class name
		static CRuntimeClass* CreateRaw(const char *pClassName);
		// Returns a raw pointer to a runtime class created from from class name
		static CRuntimeClass* CreateRaw(const CString &ClassName);
		// Returns a smart pointer to a runtime class created from from hash
		static CRuntimeClassSP Create(int32 Hash);
		// Returns a smart pointer to a runtime class created from from class name
		static CRuntimeClassSP Create(const char *pClassName);
		// Returns a smart pointer to a runtime class created from from class name
		static CRuntimeClassSP Create(const CString &ClassName);
		// Returns a smart pointer to a runtime class created from C++ class type
		template <typename T> static TSharedPtr<T> Create();

		// Register a runtime class to the class factory
		static void Register(int32 Hash, CreateClassFunc pfnCreateFunc);
		// Register a runtime class to the class factory
		static void Register(const char *pClassName, CreateClassFunc pfnCreateFunc);

		// Returns the hash value of a class name
		static int32 GetClassHash(const char *pClassName);

	private:
		static int32 m_nClasses;
		static SClass m_pClasses[MAX_CLASSES];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Create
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
	template <typename T>
	bool RTC_IsClass(const CRuntimeClass *pRTC)
	{
		return pRTC && pRTC->IsClass(T::s_GetClassHash());
	}

	template <typename T, typename TRTC>
	bool RTC_IsClass(const TSharedPtr<TRTC> &RTC)
	{
		return RTC.IsValidPtr() && RTC->IsClass(T::s_GetClassHash());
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

	template <typename T, typename TRTC>
	TSharedPtr<T> RTC_Cast(const TSharedPtr<TRTC> &RTC)
	{
		if (RTC.IsValidPtr() && RTC_IsClass<T>(RTC))
			return RTC.template StaticCast<T>();

		return TSharedPtr<T>();
	}
}

// ----------------------------------------------------------------
// Macros

// Declare runtime class with single inheritance
#define F_RTC_DECLARE(Class, BaseClass)												\
	public:																			\
		typedef Class CThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		int32 GetClassHash() const { return Class::s_GetClassHash(); }				\
		static int32 s_GetClassHash()												\
		{																			\
			static int32 SourceHash = Hash32(#Class);										\
			return SourceHash;															\
		}																			\
		virtual bool IsClass(int32 OtherClassHash) const							\
		{																			\
			if (OtherClassHash == CThisClass::s_GetClassHash())						\
				return true;														\
			return BaseClass::IsClass(OtherClassHash);								\
		}																			\
	private:

// Declare runtime class with double inheritance
#define F_RTC_DECLARE2(Class, BaseClass1, BaseClass2)								\
	public:																			\
		typedef Class CThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		int32 GetClassHash() const { return Class::s_GetClassHash(); }				\
		static int32 s_GetClassHash()												\
		{																			\
			static int32 SourceHash = Hash32(#Class);										\
			return SourceHash;															\
		}																			\
		virtual bool IsClass(int32 OtherClassHash) const							\
		{																			\
			if (OtherClassHash == CThisClass::s_GetClassHash())						\
				return true;														\
			return	BaseClass1::IsClass(OtherClassHash) ||							\
					BaseClass2::IsClass(OtherClassHash);							\
		}																			\
	private:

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
