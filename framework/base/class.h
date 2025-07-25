// ----------------------------------------------------------------
// File: class.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/hash/stringhash.h>
#include <framework/base/types/sharedptr.h>

class FClass;
class FString;

typedef FWeakPtr<FClass> FClassWP;
typedef FSharedPtr<FClass> FClassSP;

// ----------------------------------------------------------------
// Class:		FClass
// Description: The base class of all objects. Provides run-time
//				type information and creation through the factory
// ----------------------------------------------------------------
class FClass
{
	F_DELETE_COPY_MOVE_ASSIGN(FClass);

public:
	FClass() = default;
	virtual ~FClass() = default;

	// Construct class
	virtual void ClassConstruct(const FSharedPtr<FClass>& This) { m_This = This; }
	// Returns the class name
	virtual const char* GetClassName() const { return "FClass"; }
	// Returns the hash value of the class name
	virtual const FStringHash& GetClassNameHash() const { return FClass::GetClassNameHashStatic(); }
	// Returns true if the specified class is the same or a base class
	virtual bool IsClass(uint32 OtherClassHash) const { return OtherClassHash == FClass::GetClassNameHashStatic(); }

	template <typename TCLASS>
	bool IsClass() const
	{
		return IsClass(TCLASS::GetClassNameHashStatic());
	}

	// Returns the hash value of the class name
	static const FStringHash& GetClassNameHashStatic()
	{
		static FStringHash Hash("FClass");
		return Hash;
	}

	FClassWP GetThisWeak() const { return m_This; }
	FClassSP GetThis() const { return m_This.Lock(); }

private:
	// Smart pointer to 'this'
	FClassWP m_This;
};

// ----------------------------------------------------------------
// Class:		FClassFactory
// Description: N/A
// ----------------------------------------------------------------
class FClassFactory
{
	enum
	{
		// Maximum number of registered classes
		MAX_CLASSES = 512
	};

public:
	typedef FClass* (*CreateClassFunc)();

	struct LClassCreate
	{
		uint32 m_Hash;
		CreateClassFunc m_pfnCreate;
	};

	FClassFactory();

public:
	// Returns a raw pointer to a class created from from class name
	static FClass* CreateRaw(const FStringHash& ClassName);
	// Returns a smart pointer to a class created from from hash
	static FSharedPtr<FClass> Create(const FStringHash& ClassName);
	// Returns a smart pointer to a class created from C++ class type
	template <typename T> static FSharedPtr<T> Create();
	// Returns a smart pointer to a class created from C++ class type
	template <typename T, typename TDeleter> static FSharedPtr<T> Create();

	// Register a class to the class factory
	static void Register(const FStringHash&, CreateClassFunc pfnCreateFunc);

private:
	static LClassCreate ms_aClasses[MAX_CLASSES];
	static int ms_nClasses;
};

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FClassFactory::Create()
{
	FSharedPtr<FClass> Class(new T);
	Class->ClassConstruct(Class);
	return FSafeCast<T>(Class);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
FSharedPtr<T> FClassFactory::Create()
{
	FSharedPtr<FClass> Class(new T, TDeleter());
	Class->ClassConstruct(Class);
	return FSafeCast<T>(Class);
}

// ----------------------------------------------------------------
// Function:	FDynamicCast
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FDynamicCast(FClass* pClass)
{
	if (pClass != nullptr && pClass->IsClass<T>())
		return static_cast<T*>(pClass);
	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FDynamicCast
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FDynamicCast(const FClass* pClass)
{
	return FDynamicCast<T>((FClass*)pClass);
}

// ----------------------------------------------------------------
// Macros

// Declare class with single inheritance
#define F_CLASS_DECLARE(Class, SuperClass)													\
	public:																					\
		typedef Class LThisClass;															\
		typedef SuperClass LSuperClass;														\
		virtual const char* GetClassName() const override { return #Class; }				\
		virtual const FStringHash& GetClassNameHash() const override						\
		{																					\
			return Class::GetClassNameHashStatic();											\
		}																					\
		static const FStringHash& GetClassNameHashStatic()									\
		{																					\
			static FStringHash Hash(#Class);												\
			return Hash;																	\
		}																					\
		virtual bool IsClass(uint32 OtherClassHash) const override							\
		{																					\
			if (OtherClassHash == Class::GetClassNameHashStatic())							\
				return true;																\
			return SuperClass::IsClass(OtherClassHash);										\
		}																					\
		template <typename TCLASS>															\
		bool IsClass() const																\
		{																					\
			return IsClass(TCLASS::GetClassNameHashStatic());								\
		}																					\
	private:

// Declare class with double inheritance
#define F_CLASS_DECLARE2(Class, SuperClass1, SuperClass2)									\
	public:																					\
		typedef Class LThisClass;															\
		virtual const char* GetClassName() const override { return #Class; }				\
		virtual const FStringHash& GetClassNameHash() const	override						\
		{																					\
			return Class::GetClassNameHashStatic();											\
		}																					\
		static const FStringHash& GetClassNameHashStatic()									\
		{																					\
			static FStringHash Hash(#Class);												\
			return Hash;																	\
		}																					\
		virtual bool IsClass(uint32 OtherClassHash) const override							\
		{																					\
			if (OtherClassHash == Class::GetClassNameHashStatic())							\
				return true;																\
			return	SuperClass1::IsClass(OtherClassHash) ||									\
					SuperClass2::IsClass(OtherClassHash);									\
		}																					\
		template <typename TCLASS>															\
		bool IsClass() const																\
		{																					\
			return IsClass(TCLASS::GetClassNameHashStatic());								\
		}																					\
	private:

// Register a class in the factory
#define F_CLASS_REGISTER(Class)																\
	FClass* FClassCreate_##Class() { return new Class; }									\
	void FClassReference_##Class() { Class* pInstance = nullptr; (void)pInstance; }			\
	struct FClassRegister_##Class															\
	{																						\
		FClassRegister_##Class()															\
		{																					\
			FClassFactory::Register(#Class, FClassCreate_##Class);							\
		}																					\
	} g_ClassRegister_##Class;

// Register a class in the factory, extended version
#define F_CLASS_REGISTER_EX(Class, Tag)														\
	FClass* FClassCreate_##Class() { return new Class; }									\
	void FClassReference_##Class() { Class* pInstance = nullptr; (void)pInstance; }			\
	struct FClassRegister_##Class															\
	{																						\
		FClassRegister_##Class()															\
		{																					\
			FClassFactory::Register(Tag, FClassCreate_##Class);								\
			FClassFactory::Register(#Class, FClassCreate_##Class);							\
		}																					\
	} g_ClassRegister_##Class;

// Makes sure that the class is not stripped by the optimizer
#define F_CLASS_LINK(Class)																	\
	extern void FClassReference_##Class();													\
	struct FClassReferencer_##Class															\
	{																						\
		FClassReferencer_##Class()															\
		{																					\
			FClassReference_##Class();														\
		}																					\
	} g_ClassReferencer_##Class;

// Does not really belong here anymore
#define F_TYPEHASH(Type) FHash32(#Type)
