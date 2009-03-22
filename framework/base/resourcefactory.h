// ----------------------------------------------------------------
// File: resourcefactory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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

	// Resource factory
	class CResourceFactory
	{
	public:
		// Resource loader
		class IResourceLoader
		{
		public:
			virtual CResourceSPtr Create(CInputStream &) pure;
			virtual int32 GetResourceClassHash() pure;
		};

		template <typename TRESOURCE, typename TLOADER>
		class TResourceLoader : public IResourceLoader
		{
		public:
			CResourceSPtr Create(CInputStream &Stream);
			int32 GetResourceClassHash() { return TRESOURCE::GetClassHash(); }
		};

	public:
		template <typename TRESOURCE> 
		static TSharedPtr<TRESOURCE>	Create(CInputStream &); // Creates a resource from a stream
		static CResourceSPtr			Create(CInputStream &); // Creates a resource from a stream

		static void						AddLoader(const char *pFormat, IResourceLoader *pLoader);

	private:
		enum
		{
			MAX_RESOURCE_LOADERS = 64
		};

		struct SLoader
		{
			SLoader() : m_FormatHash(0) { }

			int32 m_FormatHash;
			TScopedPtr<IResourceLoader> m_Loader;
		};

		static int ms_NumLoaders;
		static SLoader ms_Loaders[MAX_RESOURCE_LOADERS];
	};

	// Contains weak references to all created resources of a specific type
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

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename TRESOURCE>
	TSharedPtr<TRESOURCE> CResourceFactory::Create(CInputStream &Stream)
	{
		int32 FormatHash = GetHash(Stream.GetFormat());
		int32 ResourceHash = TRESOURCE::GetClassHash();

		// Make sure that the formats are the same
		for (int i = 0; i < ms_NumLoaders; i++)
		{
			if (ms_Loaders[i].m_FormatHash == FormatHash && ms_Loaders[i].m_Loader->GetResourceClassHash() == ResourceHash)
			{
				return ms_Loaders[i].m_Loader->Create(Stream).template StaticCast<TRESOURCE>();
			}
		}

		return TRESOURCE::GetDummyResource();
	}

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename TRESOURCE, typename TLOADER>
	CResourceSPtr CResourceFactory::TResourceLoader<TRESOURCE, TLOADER>::Create(CInputStream &Stream)
	{
		int32 Hash = Stream.GetHash();

		// Check if this resource already is created
		TSharedPtr<TRESOURCE> Resource = TResourceCollection<TRESOURCE>::Get(Hash);

		if (!Resource)
		{
			Resource = TLOADER::CreateResource(Stream);

			if (Resource)
			{
				TResourceCollection<TRESOURCE>::Add(Hash, Resource);
				Resource->SetDebugFilename(Stream.GetDebugName());
			}
			else
			{
				FW_TRACE("CResourceFactory: Could not create resource '%s'\n", Stream.GetDebugName().GetPointer());
				Resource = TRESOURCE::GetDummyResource();
			}
		}

		return Resource.template StaticCast<CResource>();
	}

	// ----------------------------------------------------------------
	// Name:		Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TResourceCollection<T>::Clear()
	{
		ms_Resources.Clear();
	}

	// ----------------------------------------------------------------
	// Name:		Add
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TResourceCollection<T>::Add(int32 Hash, const TWeakPtr<T> &Resource)
	{
		ms_Resources[Hash] = Resource;
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(int32 Hash)
	{
		typename TMap< int, TWeakPtr<T> >::CIterator It = ms_Resources.Find(Hash);

		if (It.IsValid() && !(*It).Expired())
			return (*It).Lock();

		return TSharedPtr<T>();
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(const char *pFilename)
	{
		return Get(GetHash(pFilename));
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(const CString &Filename)
	{
		return Get(GetHash(Filename));
	}
	
	template <typename T> typename TResourceCollection<T>::ContainerType TResourceCollection<T>::ms_Resources;
}

#define FW_RESOURCE_LOADER_DECLARE(ResourceClass, Format)						\
	public:																		\
		typedef ResourceClass ResourceType;										\
		static const char* GetResourceFormat() { return Format; }				\
		static TSharedPtr<ResourceClass> CreateResource(CInputStream &);		\
	private:

#define FW_RESOURCE_LOADER_REGISTER(Loader)										\
	struct SResourceLoader_##Loader {											\
		SResourceLoader_##Loader() {											\
			CResourceFactory::AddLoader(Loader::GetResourceFormat(),			\
				new CResourceFactory::TResourceLoader<Loader::ResourceType,		\
				Loader>());														\
		}																		\
	} ResourceLoader_##Loader;													\
	void Reference_##Loader() { Loader *pTouched = 0x0; }

#endif
