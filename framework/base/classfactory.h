// ----------------------------------------------------------------
// File: classfactory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CLASSFACTORY
#define FRAMEWORK_CLASSFACTORY

#include <framework/base/base.h>

namespace NFramework
{
	template <typename T, typename TAG>
	class TClassFactory
	{
		enum
		{
			MAX_CREATORS = 128
		};

		typedef void*(*ClassCreateFunc)();

		struct SCreator
		{
			TAG m_Tag;
			ClassCreateFunc m_pfnFunc;
		};

	public:
		TClassFactory();
		~TClassFactory();

		T*			Create(TAG Tag);
		void		Register(TAG Tag, ClassCreateFunc Func);

	private:
		int			m_NumCreators;
		SCreator	m_Creators[MAX_CREATORS];
	};

	// ----------------------------------------------------------------
	// Name:		TClassFactory
	// Description: None
	// ----------------------------------------------------------------
	template <typename T, typename TAG>
	NFramework::TClassFactory<T, TAG>::TClassFactory() : m_NumCreators(0)
	{
	}

	// ----------------------------------------------------------------
	// Name:		TClassFactory
	// Description: None
	// ----------------------------------------------------------------
	template <typename T, typename TAG>
	NFramework::TClassFactory<T, TAG>::~TClassFactory()
	{
	}

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename T, typename TAG>
	T* NFramework::TClassFactory<T, TAG>::Create(TAG Tag)
	{
		for (int i = 0; i < m_NumCreators; i++)
		{
			if (m_Creators[i].m_Tag == Tag)
				return (T*)m_Creators[i].m_pfnFunc();
		}

		return 0x0;
	}

	// ----------------------------------------------------------------
	// Name:		Register
	// Description: None
	// ----------------------------------------------------------------
	template <typename T, typename TAG>
	void NFramework::TClassFactory<T, TAG>::Register(TAG Tag, ClassCreateFunc Func)
	{
		Assert(m_NumCreators < MAX_CREATORS);

		SCreator Creator;
		Creator.m_Tag = Tag;
		Creator.m_pfnFunc = Func;

		m_Creators[m_NumCreators++] = Creator;
	}
}

#endif
