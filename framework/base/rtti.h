// ----------------------------------------------------------------
// File: rtti.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RTTI
#define FRAMEWORK_RTTI

#include "hash.h"
#include "shared_ptr.h"

namespace NFramework
{
	// Rtti base class
	class CRtti
	{
	public:
		virtual ~CRtti() { }

		template <typename T>
		friend bool RttiIsType(const CRtti *pRtti);

		static int GetTypeId()
		{
			static const int Id = GetHash("CRtti");
			return Id;
		}

	protected:
		virtual bool IsType(int Id) const
		{
			return Id == CRtti::GetTypeId();
		}
	};

	// Functions
	template <typename T>
	bool RttiIsType(const CRtti *pRtti)
	{
		return pRtti && pRtti->IsType(T::GetTypeId());
	}

	template <typename T>
	T* RttiCast(CRtti *pObj)
	{
		if (pObj && RttiIsType<T>(pObj))
			return (T*)pObj;

		return 0x0;
	}

	template <typename T>
	const T* RttiCast(const CRtti *pObj)
	{
		if (pObj && RttiIsType<T>(pObj))
			return (const T*)pObj;

		return 0x0;
	}
}

// Macros
#define FW_RTTI_SINGLE_INHERITANCE(ThisClass, BaseClass)						\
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

#define FW_RTTI_DOUBLE_INHERITANCE(ThisClass, BaseClass1, BaseClass2)			\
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

#endif
