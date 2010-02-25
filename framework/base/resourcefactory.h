// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: resourcefactory.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RESOURCEFACTORY
#define FRAMEWORK_RESOURCEFACTORY

#include <framework/base/map.h>
#include <framework/base/hash.h>
#include <framework/base/file.h>
#include <framework/base/string.h>
#include <framework/base/resource.h>
#include <framework/base/smartptr.h>

namespace NFramework
{
	class CInputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResourceContext
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CResourceContext
	{
	public:
		void Load();

		bool Reload();
		bool ReloadAll();
	};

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
			virtual CResourceSP Load(CInputStream &, int32 SourceHash, bool bFallback) pure;
			virtual bool Reload(CInputStream &, int32 SourceHash) pure;
			virtual int32 GetResourceClassHash() pure;
		};

		// Resource loader implementation
		template <typename TLOADER>
		class TResourceLoader : public IResourceLoader
		{
		public:
			CResourceSP Load(CInputStream &, int32 SourceHash, bool bFallback = true);
			bool Reload(CInputStream &, int32 SourceHash);
			int32 GetResourceClassHash() { return TLOADER::CResourceClass::s_GetClassHash(); }
		};

		// Loader
		struct SLoader
		{
			SLoader() : m_FormatHash(0) { }

			int32 m_FormatHash;
			TScopePtr<IResourceLoader> m_Loader;
		};

	public:
		// Creates a resource
		static CResourceSP Load(CInputStream &);
		// Creates a resource of the specified type
		static CResourceSP Load(CInputStream &, int32 SourceHash, int32 FormatHash);
		// Creates a resource of the specified type
		template <typename TRESOURCE> static TSharedPtr<TRESOURCE> Load(CInputStream &, bool bFallback = true);
		// Creates a resource of the specified type
		template <typename TRESOURCE> static TSharedPtr<TRESOURCE> Load(const CString &Filename, bool bFallback = true);

		// TBA
		static bool Reload(CInputStream &, int32 SourceHash);

		// Register new resource loader
		template <typename TLOADER> static void RegisterLoader();

	private:
		static int ms_nLoaders;
		static SLoader ms_Loaders[MAX_RESOURCE_LOADERS];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Load
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TRESOURCE>
	TSharedPtr<TRESOURCE> CResourceFactory::Load(CInputStream &rStream, bool bFallback)
	{
		if (rStream.IsReady())
		{
			int32 FormatHash = rStream.GetFormatHash();
			int32 ResourceClassHash = TRESOURCE::s_GetClassHash();

			// Make sure that the formats are the same
			for (int i = ms_nLoaders; i--;)
			{
				if (ms_Loaders[i].m_FormatHash == FormatHash && ms_Loaders[i].m_Loader->GetResourceClassHash() == ResourceClassHash)
					return ms_Loaders[i].m_Loader->Load(rStream, rStream.GetSourceHash(), bFallback);
			}
		}

		return bFallback ? TRESOURCE::CreatePlaceholder(CResource::GetPlaceholderStamp(rStream)) : TSharedPtr<TRESOURCE>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Load
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TRESOURCE>
	TSharedPtr<TRESOURCE> CResourceFactory::Load(const CString &Filename, bool bFallback)
	{
		CBlockFileReader FileStream(Filename);
		return Load<TRESOURCE>(FileStream, bFallback);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RegisterLoader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TLOADER>
	void CResourceFactory::RegisterLoader()
	{
		F_ASSERT(ms_nLoaders < MAX_RESOURCE_LOADERS);
		ms_Loaders[ms_nLoaders].m_FormatHash = Hash32(TLOADER::GetResourceFormat());
		ms_Loaders[ms_nLoaders].m_Loader.Reset(FNew TResourceLoader<TLOADER>);
		ms_nLoaders++;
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
		typedef TMap< int32, TWeakPtr<T> > CContainer;	

	public:
		static void Clear();
		static void Add(int32 Hash, const TWeakPtr<T> &);
		static TSharedPtr<T> Get(int32 Hash);
		static TSharedPtr<T> Get(const char *pFilename);
		static TSharedPtr<T> Get(const CString &Filename);

	private:
		static CContainer ms_Resources;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Load
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TLOADER>
	CResourceSP CResourceFactory::TResourceLoader<TLOADER>::Load(CInputStream &rStream, int32 SourceHash, bool bFallback)
	{
		typedef typename TLOADER::CResourceClass CResourceClass;

		// Check if this resource already is created
		TSharedPtr<CResourceClass> Resource = TResourceCollection<CResourceClass>::Get(SourceHash);

		if (Resource.IsNullPtr())
		{
			Resource = CClassFactory::Create<TLOADER::CResourceClass>();

			if (TLOADER::LoadResource(rStream, Resource) && Resource.IsValidPtr())
			{
				Resource->SetDebugFilename(rStream.GetDebugName());
			}
			else if (bFallback)
			{
//				F_TRACE("<ENGINE.RESOURCE> Failed to create resource '%s'\n", rStream.GetDebugName().GetPtr());
				Resource = CResourceClass::CreatePlaceholder(CResource::GetPlaceholderStamp(rStream));
			}

			if (Resource.IsValidPtr())
				TResourceCollection<typename TLOADER::CResourceClass>::Add(SourceHash, Resource);
		}

		return Resource;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reload
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TLOADER>
	bool CResourceFactory::TResourceLoader<TLOADER>::Reload(CInputStream &rStream, int32 SourceHash)
	{
		typedef typename TLOADER::CResourceClass CResourceClass;

		TSharedPtr<CResourceClass> Resource = TResourceCollection<CResourceClass>::Get(SourceHash);

		if (Resource.IsValidPtr())
			return TLOADER::LoadResource(rStream, Resource);

		return false;
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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

		if (It && !(*It).Expired())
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

	template <typename T> typename TResourceCollection<T>::CContainer TResourceCollection<T>::ms_Resources;
}

#define F_RESOURCELOADER_DECLARE(ResourceClass, m_Format)							\
	public:																			\
		typedef ResourceClass CResourceClass;										\
		static const char* GetResourceFormat() { return m_Format; }					\
		static bool LoadResource(CInputStream &, TSharedPtr<ResourceClass> &);		\
	private:

#define F_RESOURCELOADER_DEFINE(Loader)												\
	struct SResourceLoader_##Loader {												\
		SResourceLoader_##Loader() {												\
			CResourceFactory::RegisterLoader<Loader>();								\
		}																			\
	} g_ResourceLoader_##Loader;													\
	void RTC_Reference_##Loader() { Loader *pInstance = 0x0; }

#endif
