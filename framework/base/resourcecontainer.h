// ----------------------------------------------------------------
// File: resourcecontainer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RESOURCECONTAINER
#define FRAMEWORK_RESOURCECONTAINER

#include <framework/base/hash.h>
#include <framework/base/vector.h>
#include <framework/base/shared_ptr.h>
#include <framework/base/resource.h>

namespace NFramework
{
	class CString;

	// A resource container owns the resources
	class CResourceContainer
	{
	public:
		CResourceContainer();
		~CResourceContainer();

		void	Add(const CSharedResourcePtr &);
		void	ReleaseAll();

	private:
		TVector<CSharedResourcePtr> m_Resources;
	};
}

#endif
