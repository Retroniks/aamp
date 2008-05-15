// ----------------------------------------------------------------
// File: rtti.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RTTI
#define FRAMEWORK_RTTI

#include "hash.h"

// Macros
#define RTTI_SINGLE_INHERITANCE(ThisClass, BaseClass)						\
	public:																	\
		static int GetTypeId()												\
		{																	\
			static const int Id = GetHash(#ThisClass);						\
			return Id;														\
		}																	\
	protected:																\
		virtual bool IsType(int Id) const									\
		{																	\
			if (Id == ThisClass::GetTypeId())								\
				return true;												\
			return BaseClass::IsType(Id);									\
		}																	\

#define RTTI_DOUBLE_INHERITANCE(ThisClass, BaseClass1, BaseClass2)			\
	public:																	\
		static int GetTypeId()												\
		{																	\
			static const int Id = GetHash(#ThisClass);						\
			return Id;														\
		}																	\
	protected:																\
		virtual bool IsType(int Id) const									\
		{																	\
			if (Id == ThisClass::GetTypeId())								\
				return true;												\
			if (BaseClass1::IsType(Id) || BaseClass2::IsType(Id))			\
				return true;												\
			return false;													\
		}																	\

// Rtti must inheritance this class
class CRtti
{
public:
	virtual ~CRtti() { }

	template <typename T>
	bool IsType()
	{
		return IsType(T::GetTypeId());
	}

protected:
	static int GetTypeId()
	{
		static const int Id = GetHash("CRtti");
		return Id;
	}

	virtual bool IsType(int Id) const
	{
		return Id == CRtti::GetTypeId();
	}
};

// Functions
template< typename T >
T* RttiCast(CRtti *pObj)
{
	if (pObj && pObj->IsType<T>())
		return (T*)pObj;

	return 0x0;
}

template< typename T >
const T* RttiCast(const CRtti *pObj)
{
	if (pObj && pObj->IsType<T>())
		return (const T*)pObj;

	return 0x0;
}

#endif
