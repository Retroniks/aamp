// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: resourcefactory.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RESOURCEFACTORY
#define FRAMEWORK_RESOURCEFACTORY

#include <framework/base/map.h>
#include <framework/base/hash.h>
#include <framework/base/stream.h>
#include <framework/base/string.h>
#include <framework/base/resource.h>
#include <framework/base/shared_ptr.h>
#include <framework/base/scoped_ptr.h>

namespace NFramework
{
	class CInputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResourceFactory
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CResourceFactory
	{
		enum
		{
			MAX_RESOURCE_LOADERS = 64
		};

		// Resource loader interface
		class IResourceLoader
		{
		public:
			virtual CResourceSPtr Create(CInputStream &) pure;
			virtual int32 GetResourceClassHash() pure;
		};

		// Resource loader implementation
		template <typename TLOADER>
		class TResourceLoader : public IResourceLoader
		{
		public:
			CResourceSPtr Create(CInputStream &Stream);
			int32 GetResourceClassHash() { return TLOADER::CResourceClass::GetClassHash(); }
		};

		// Loader proxy
		struct SLoaderProxy
		{
			SLoaderProxy() : m_FormatHash(0) { }

			int32 m_FormatHash;
			TScopedPtr<IResourceLoader> m_Loader;
		};

	public:
		// Creates a resource
		static CResourceSPtr Create(CInputStream &);
		// Creates a resource of the specified type
		template <typename TRESOURCE> static TSharedPtr<TRESOURCE> Create(CInputStream &);
		// Register new resource loader
		template <typename TLOADER> static void RegisterLoader();

	private:
		static int ms_NumLoaders;
		static SLoaderProxy ms_Loaders[MAX_RESOURCE_LOADERS];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Create
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TRESOURCE>
	TSharedPtr<TRESOURCE> CResourceFactory::Create(CInputStream &Stream)
	{
		int32 FormatHash = Hash32(Stream.GetFormat());
		int32 ResourceHash = TRESOURCE::GetClassHash();

		// Make sure that the formats are the same
		for (int i = ms_NumLoaders; i--;)
		{
			if (ms_Loaders[i].m_FormatHash == FormatHash && ms_Loaders[i].m_Loader->GetResourceClassHash() == ResourceHash)
			{
				return ms_Loaders[i].m_Loader->Create(Stream).template StaticCast<TRESOURCE>();
			}
		}

		return TRESOURCE::GetDummyResource();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Create
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TLOADER>
	CResourceSPtr CResourceFactory::TResourceLoader<TLOADER>::Create(CInputStream &Stream)
	{
		typedef TLOADER::CResourceClass CResourceClass;

		int32 Hash = Stream.GetHash();

		// Check if this resource already is created
		TSharedPtr<CResourceClass> Resource = TResourceCollection<CResourceClass>::Get(Hash);

		if (Resource.IsNullPtr())
		{
			Resource = TLOADER::CreateResource(Stream);

			if (Resource.IsValidPtr())
			{
				TResourceCollection<TLOADER::CResourceClass>::Add(Hash, Resource);
				Resource->SetDebugFilename(Stream.GetDebugName());
			}
			else
			{
				F_TRACE("CResourceFactory: Could not create resource '%s'\n", Stream.GetDebugName().GetPtr());
				Resource = CResourceClass::GetDummyResource();
			}
		}

		return Resource.template StaticCast<CResource>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RegisterLoader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TLOADER>
	void CResourceFactory::RegisterLoader()
	{
		F_ASSERT(ms_NumLoaders < MAX_RESOURCE_LOADERS);
		ms_Loaders[ms_NumLoaders].m_FormatHash = Hash32(TLOADER::GetResourceFormat());
		ms_Loaders[ms_NumLoaders].m_Loader.Reset(new TResourceLoader<TLOADER>);
		ms_NumLoaders++;
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TResourceCollection
	// Description: Contains weak references to all created
	//				resources of a specific type
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TResourceCollection
	{
		typedef TMap< int, TWeakPtr<T> > ContainerType;	

	public:
		static void Clear();
		static void Add(int32 Hash, const TWeakPtr<T> &);
		static TSharedPtr<T> Get(int32 Hash);
		static TSharedPtr<T> Get(const char *pFilename);
		static TSharedPtr<T> Get(const CString &Filename);

	private:
		static ContainerType ms_Resources;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TResourceCollection<T>::Clear()
	{
		ms_Resources.Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Add
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TResourceCollection<T>::Add(int32 Hash, const TWeakPtr<T> &Resource)
	{
		ms_Resources[Hash] = Resource;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Get
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(int32 Hash)
	{
		typename TMap< int, TWeakPtr<T> >::CIterator It = ms_Resources.Find(Hash);

		if (It.IsValid() && !(*It).Expired())
			return (*It).Lock();

		return TSharedPtr<T>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Get
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(const char *pFilename)
	{
		return Get(Hash32(pFilename));
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Get
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(const CString &Filename)
	{
		return Get(Hash32(Filename));
	}
	
	template <typename T> typename TResourceCollection<T>::ContainerType TResourceCollection<T>::ms_Resources;
}

#define F_RESOURCELOADER_DECLARE(ResourceClass, Format)							\
	public:																		\
		typedef ResourceClass CResourceClass;									\
		static const char* GetResourceFormat() { return Format; }				\
		static TSharedPtr<ResourceClass> CreateResource(CInputStream &);		\
	private:

#define F_RESOURCELOADER_DEFINE(Loader)											\
	struct SResourceLoader_##Loader {											\
		SResourceLoader_##Loader() {											\
			CResourceFactory::RegisterLoader<Loader>();							\
		}																		\
	} g_ResourceLoader_##Loader;												\
	void RTC_Reference_##Loader() { Loader *pInstance = 0x0; }

#endif
