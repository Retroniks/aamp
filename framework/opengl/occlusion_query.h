// ----------------------------------------------------------------
// File: occlusion_query.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_OCCLUSION_QUERY
#define FRAMEWORK_OCCLUSION_QUERY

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

		void			Create();
		void			Release();

		void			Begin();
		void			End();
		bool			ResultAvailable();
		int32			Result();

	private:
		uintr			m_hQuery;
	};
}

#endif
