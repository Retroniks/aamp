// ----------------------------------------------------------------
// File: propertyblock.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PROPERTYBLOCK
#define FRAMEWORK_PROPERTYBLOCK

#include "propertycontainer.h"

namespace NFramework
{
	// A read-only property container optimized for memory and speed
	class CPropertyBlock
	{
	public:
		CPropertyBlock();
		~CPropertyBlock();

		void		Clear();
		void		Create(void *pData, int32 DataSize);
		void		Create(const CPropertyContainer &);

		CPropertyBlock GetContainer(int32 Key);

		template <typename TValue> bool GetValue(int32 Key, TValue &rValue) const;

	private:
		bool		m_bUserAllocated : 1;
		uint8*		m_pData;
		int32		m_DataSize;
	};
}

#endif
