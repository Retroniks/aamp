// ----------------------------------------------------------------
// File: occlusionquery.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_OCCLUSION_QUERY
#define FRAMEWORK_OCCLUSION_QUERY

#include <framework/base/base.h>

namespace NFramework
{
	//
	// Occlusion Query
	//
	class COcclusionQuery
	{
	public:
		COcclusionQuery();
		~COcclusionQuery();

		void	Create();
		void	Release();

		void	Begin();
		void	End();
		bool	IsResultAvailable();
		int32	GetResult();

	private:
		uint	m_hQuery;
	};
}

#endif
