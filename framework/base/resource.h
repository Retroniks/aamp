// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: resource.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RESOURCE
#define FRAMEWORK_RESOURCE

#include <framework/base/hash.h>
#include <framework/base/class.h>
#include <framework/base/array.h>
#include <framework/base/smartptr.h>

#ifndef D_CONF_RELEASE
#include <framework/base/string.h>
#endif

namespace NFramework
{
	class CResource;
	class CInputStream;

	typedef TWeakPtr<CResource> CResourceWP;
	typedef TSharedPtr<CResource> CResourceSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResource
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CResource : public CClass
	{
		F_CLASS_DECLARE(CResource, CClass);
		F_CLASS_COPYPROTECT(CResource);

	public:
		CResource() { }
		virtual ~CResource() { }

		void SetDebugFilename(const CString &Filename)
		{
#ifndef D_CONF_RELEASE
			m_Filename = Filename;
#endif
		}

		static CString GetPlaceholderStamp(CInputStream &);

	private:
#ifndef D_CONF_RELEASE
		CString m_Filename;
#endif
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResource
	// Description: Keeps resources alive
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CResourceContainer
	{
	public:
		CResourceContainer();
		~CResourceContainer();

		void Add(const CResourceSP &);
		void Clear();

	private:
		TArray<CResourceSP> m_Resources;
	};
}

// Macros
#define F_RESOURCE_DECLARE(Class, Path)										\
	public:																	\
		static const char* GetResourcePath() { return Path; }				\
		static TSharedPtr<Class> CreatePlaceholder(const CString &Stamp);	\
	private:

#endif
