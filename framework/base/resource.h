// ----------------------------------------------------------------
// File: resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RESOURCE
#define FRAMEWORK_RESOURCE

#include <framework/base/shared_ptr.h>

namespace NFramework
{
	// Resource
	class CResource
	{
	public:
		CResource() { }
		virtual ~CResource() { }

	private:
		CResource(const CResource &) { }
		void operator = (const CResource &) { }
	};

	typedef TWeakPtr<CResource> CWeakResourcePtr;
	typedef TSharedPtr<CResource> CSharedResourcePtr;
}

#endif
