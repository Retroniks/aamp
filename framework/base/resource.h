// ----------------------------------------------------------------
// File: resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RESOURCE
#define FRAMEWORK_RESOURCE

#include <framework/base/hash.h>
#include <framework/base/shared_ptr.h>

#ifndef CONF_RELEASE
#include <framework/base/string.h>
#endif

namespace NFramework
{
	// Resource
	class CResource
	{
	public:
		CResource() { }
		virtual ~CResource() { }

		void SetDebugFilename(const CString &Filename)
		{
#ifndef CONF_RELEASE
			m_Filename = Filename;
#endif
		}

	private:
		CResource(const CResource &) { }
		void operator = (const CResource &) { }

#ifndef CONF_RELEASE
		CString m_Filename;
#endif
	};

	typedef TWeakPtr<CResource> CResourceWPtr;
	typedef TSharedPtr<CResource> CResourceSPtr;
}

#define FW_DECLARE_RESOURCE_CLASS(Class, Path) \
	public: \
	static int GetResourceClassId() { return GetHash(#Class); } \
	static const char* GetResourcePath() { return Path; } \
	static TSharedPtr<Class> GetDummyResource();

#endif
