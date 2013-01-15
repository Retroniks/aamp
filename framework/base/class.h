// ----------------------------------------------------------------
// File: class.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/adt/smartptr.h>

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
	F_DISALLOW_COPY_AND_ASSIGN(FClass);

public:
	FClass() { }
	virtual ~FClass() { }

	//
	virtual void ClassConstruct(const FSharedPtr<FClass>& This)
	{
		m_This = This;
	}

	// Returns the class name
	virtual const char* GetClassName() const
	{
		return "FClass";
	}

	// Returns the hash value of the class name
	virtual uint32 GetClassNameHash() const
	{
		return FClass::GetClassNameHashStatic();
	}

	// Returns true if the specified class is the same or a base class
	virtual bool IsClass(uint32 OtherClassHash) const
	{
		return OtherClassHash == FClass::GetClassNameHashStatic();
	}

	template <typename TCLASS>
	bool IsClass() const
	{
		return IsClass(TCLASS::GetClassNameHashStatic());
	}

	// Returns the hash value of the class name
	static uint32 GetClassNameHashStatic()
	{
		static uint32 Hash = FHash32("FClass");
		return Hash;
	}

	template <typename TCLASS>
	TCLASS* SafeCast()
	{
		F_ASSERT2(IsClass<TCLASS>(), "Illegal pointer cast");
		return static_cast<TCLASS*>(this);
	}

	template <typename TCLASS>
	const TCLASS* SafeCast() const
	{
		F_ASSERT2(IsClass<TCLASS>(), "Illegal pointer cast");
		return static_cast<const TCLASS*>(this);
	}

	template <typename TCLASS>
	TCLASS* DynamicCast()
	{
		if (IsClass<TCLASS>())
			return static_cast<TCLASS*>(this);
		return nullptr;
	}

	template <typename TCLASS>
	const TCLASS* DynamicCast() const
	{
		if (IsClass<TCLASS>())
			return static_cast<const TCLASS*>(this);
		return nullptr;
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

public:
	FClassFactory();
	~FClassFactory();

	// Returns a raw pointer to a class created from from hash
	static FClass* CreateRaw(uint32 Hash);
	// Returns a raw pointer to a class created from from class name
	static FClass* CreateRaw(const char* pClassName);
	// Returns a raw pointer to a class created from from class name
	static FClass* CreateRaw(const FString& ClassName);
	// Returns a smart pointer to a class created from from hash
	static FClassSP Create(uint32 Hash);
	// Returns a smart pointer to a class created from from class name
	static FClassSP Create(const char* pClassName);
	// Returns a smart pointer to a class created from from class name
	static FClassSP Create(const FString& ClassName);
	// Returns a smart pointer to a class created from C++ class type
	template <typename T> static FSharedPtr<T> Create();

	// Register a class to the class factory
	static void Register(uint32 Hash, CreateClassFunc pfnCreateFunc);
	// Register a class to the class factory
	static void Register(const char* pClassName, CreateClassFunc pfnCreateFunc);

private:
	static int32 ms_nClasses;
	static LClassCreate ms_pClasses[MAX_CLASSES];
};

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FClassFactory::Create()
{
	FClass* pClass = FNew T;
	FClassSP Class(pClass);
	Class->ClassConstruct(Class);
	return Class.StaticCast<T>();
}

// ----------------------------------------------------------------
// Macros

// Declare class with single inheritance
#define F_CLASS_DECLARE(Class, SuperClass)													\
	public:																					\
		typedef Class LThisClass;															\
		typedef SuperClass LSuperClass;														\
		virtual const char* GetClassName() const { return #Class; }							\
		virtual uint32 GetClassNameHash() const { return Class::GetClassNameHashStatic(); }	\
		static uint32 GetClassNameHashStatic()												\
		{																					\
			static uint32 Hash = FHash32(#Class);											\
			return Hash;																	\
		}																					\
		virtual bool IsClass(uint32 OtherClassHash) const									\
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
		virtual const char* GetClassName() const { return #Class; }							\
		virtual uint32 GetClassNameHash() const { return Class::GetClassNameHashStatic(); }	\
		static uint32 GetClassNameHashStatic()												\
		{																					\
			static uint32 Hash = FHash32(#Class);											\
			return Hash;																	\
		}																					\
		virtual bool IsClass(uint32 OtherClassHash) const									\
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
	FClass* FClassCreate_##Class() { return FNew Class; }									\
	void FClassReference_##Class() { Class* pInstance = nullptr; }								\
	struct FClassRegister_##Class															\
	{																						\
		FClassRegister_##Class()															\
		{																					\
			FClassFactory::Register(#Class, FClassCreate_##Class);							\
		}																					\
	} g_ClassRegister_##Class;

// Register a class in the factory, extended version
#define F_CLASS_REGISTER_EX(Class, Tag)														\
	FClass* FClassCreate_##Class() { return FNew Class; }									\
	void FClassReference_##Class() { Class* pInstance = nullptr; }								\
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
