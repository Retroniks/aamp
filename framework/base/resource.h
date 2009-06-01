// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: resource.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RESOURCE
#define FRAMEWORK_RESOURCE

#include <framework/base/rtc.h>
#include <framework/base/hash.h>
#include <framework/base/shared_ptr.h>

#ifndef D_CONF_RELEASE
#include <framework/base/string.h>
#endif

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResource
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CResource : public CRuntimeClass
	{
		F_RTC_DECLARE(CResource, CRuntimeClass);

	public:
		CResource() { }
		virtual ~CResource() { }

		void SetDebugFilename(const CString &Filename)
		{
#ifndef D_CONF_RELEASE
			m_Filename = Filename;
#endif
		}

	private:
		CResource(const CResource &) { }
		void operator = (const CResource &) { }

#ifndef D_CONF_RELEASE
		CString m_Filename;
#endif
	};

	// Type definitions
	typedef TWeakPtr<CResource> CResourceWP;
	typedef TSharedPtr<CResource> CResourceSP;
}

// Macros
#define F_RESOURCE_DECLARE(Class, Path)							\
	public:														\
		static const char* GetResourcePath() { return Path; }	\
		static TSharedPtr<Class> GetDummyResource();			\
	private:

#endif
