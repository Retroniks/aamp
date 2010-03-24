// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: class.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CLASS
#define FRAMEWORK_CLASS

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/smartptr.h>

namespace NFramework
{
	class CClass;
	class CString;

	typedef TWeakPtr<CClass> CClassWP;
	typedef TSharedPtr<CClass> CClassSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CClass
	// Description: The base class of all objects. Provides run-time
	//				type information and creation through the class factory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CClass
	{
	public:
		virtual ~CClass() { }

		// Returns the class name
		virtual const char* GetClassName() const
		{
			return "CClass";
		}

		// Returns the hash value of the class name
		virtual int32 GetClassHash() const
		{
			return CClass::s_GetClassHash();
		}

		// Returns true if the specified class is the same or a base class
		virtual bool IsClass(int32 OtherClassHash) const
		{
			return OtherClassHash == CClass::s_GetClassHash();
		}

		// Returns the hash value of the class name
		static int32 s_GetClassHash()
		{
			static int32 Hash = Hash32("CClass");
			return Hash;
		}

		template <typename TClass>
		static bool RTC_IsClass(const CClass *pClass)
		{
			return pClass && pClass->IsClass(TClass::s_GetClassHash());
		}

		template <typename TClass0, typename TClass1>
		static bool RTC_IsClass(const TSharedPtr<TClass1> &Class)
		{
			return Class.IsValidPtr() && Class->IsClass(TClass0::s_GetClassHash());
		}

		template <typename TClass>
		static TClass* RTC_Cast(CClass *pClass)
		{
			if (pClass && RTC_IsClass<TClass>(pClass))
				return static_cast<TClass*>(pClass);

			return 0x0;
		}

		template <typename TClass>
		static const TClass* RTC_Cast(const CClass *pClass)
		{
			if (pClass && RTC_IsClass<TClass>(pClass))
				return static_cast<const TClass*>(pClass);

			return 0x0;
		}

		template <typename TClass0, typename TClass1>
		static TSharedPtr<TClass0> RTC_Cast(const TSharedPtr<TClass1> &Class)
		{
			if (Class.IsValidPtr() && RTC_IsClass<TClass0>(Class))
				return Class.template StaticCast<TClass0>();

			return TSharedPtr<TClass0>();
		}

		// Smart pointer to 'this'
		CClassWP m_This;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CClassFactory
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CClassFactory
	{
		enum 
		{
			// Maximum number of registered classes
			MAX_CLASSES = 512
		};

	public:
		typedef CClass* (*CreateClassFunc)();

		struct SClass
		{
			int32 m_Hash;
			CreateClassFunc m_pfnCreate;
		};

	public:
		CClassFactory();
		~CClassFactory();

		// Returns a raw pointer to a class created from from hash
		static CClass* CreateRaw(int32 Hash);
		// Returns a raw pointer to a class created from from class name
		static CClass* CreateRaw(const char *pClassName);
		// Returns a raw pointer to a class created from from class name
		static CClass* CreateRaw(const CString &ClassName);
		// Returns a smart pointer to a class created from from hash
		static CClassSP Create(int32 Hash);
		// Returns a smart pointer to a class created from from class name
		static CClassSP Create(const char *pClassName);
		// Returns a smart pointer to a class created from from class name
		static CClassSP Create(const CString &ClassName);
		// Returns a smart pointer to a class created from C++ class type
		template <typename T> static TSharedPtr<T> Create();

		// Register a class to the class factory
		static void Register(int32 Hash, CreateClassFunc pfnCreateFunc);
		// Register a class to the class factory
		static void Register(const char *pClassName, CreateClassFunc pfnCreateFunc);

	private:
		static int32 m_nClasses;
		static SClass m_pClasses[MAX_CLASSES];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Create
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> CClassFactory::Create()
	{
		CClass *pClass = FNew T;
		CClassSP Class(pClass);

		Class->m_This = Class;
		return Class.StaticCast<T>();
	}
}

// ----------------------------------------------------------------
// Macros

// Declare class with single inheritance
#define F_CLASS_DECLARE(Class, SuperClass)											\
	public:																			\
		typedef Class ThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		int32 GetClassHash() const { return Class::s_GetClassHash(); }				\
		static int32 s_GetClassHash()												\
		{																			\
			static int32 Hash = Hash32(#Class);										\
			return Hash;															\
		}																			\
		virtual bool IsClass(int32 OtherClassHash) const							\
		{																			\
			if (OtherClassHash == ThisClass::s_GetClassHash())						\
				return true;														\
			return SuperClass::IsClass(OtherClassHash);								\
		}																			\
	private:

// Declare class with double inheritance
#define F_CLASS_DECLARE2(Class, SuperClass1, SuperClass2)							\
	public:																			\
		typedef Class ThisClass;													\
		const char* GetClassName() const { return #Class; }							\
		int32 GetClassHash() const { return Class::s_GetClassHash(); }				\
		static int32 s_GetClassHash()												\
		{																			\
			static int32 Hash = Hash32(#Class);										\
			return Hash;															\
		}																			\
		virtual bool IsClass(int32 OtherClassHash) const							\
		{																			\
			if (OtherClassHash == ThisClass::s_GetClassHash())						\
				return true;														\
			return	SuperClass1::IsClass(OtherClassHash) ||							\
					SuperClass2::IsClass(OtherClassHash);							\
		}																			\
	private:

// Register a class in the factory
#define F_CLASS_REGISTER(Class)														\
	CClass* ClassCreate_##Class() { return FNew Class::ThisClass; }					\
	void ClassReference_##Class() { Class *pInstance = 0x0; }						\
	struct SClassRegister_##Class													\
	{																				\
		SClassRegister_##Class()													\
		{																			\
			using namespace NFramework;												\
			CClassFactory::Register(#Class, ClassCreate_##Class);					\
		}																			\
	} g_ClassRegister_##Class;

// Register a class in the factory, extended version
#define F_CLASS_REGISTER_EX(Class, Tag)												\
	CClass* ClassCreate_##Class() { return FNew Class::ThisClass; }					\
	void ClassReference_##Class() { Class *pInstance = 0x0; }						\
	struct SClassRegister_##Class													\
	{																				\
		SClassRegister_##Class()													\
		{																			\
			using namespace NFramework;												\
			CClassFactory::Register(Tag, ClassCreate_##Class);						\
			CClassFactory::Register(#Class, ClassCreate_##Class);					\
		}																			\
	} g_ClassRegister_##Class;

// Makes sure that the class is not stripped by the optimizer
#define F_CLASS_LINK(Class)															\
	extern void ClassReference_##Class();											\
	struct SClassReference_##Class													\
	{																				\
		SClassReference_##Class()													\
		{																			\
			ClassReference_##Class();												\
		}																			\
	} g_ClassReference_##Class;

// Does not really belong here anymore
#define F_TYPEHASH(Type)															\
	NFramework::Hash32(#Type)

#endif
