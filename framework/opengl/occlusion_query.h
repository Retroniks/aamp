// ----------------------------------------------------------------
// File: occlusion_query.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __OCCLUSION_QUERY_H__
#define __OCCLUSION_QUERY_H__

//
// NFramework
//
namespace NFramework
{

	//
	// COcclusionQuery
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
