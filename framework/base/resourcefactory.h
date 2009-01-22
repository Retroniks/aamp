// ----------------------------------------------------------------
// File: resourcefactory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RESOURCEFACTORY
#define FRAMEWORK_RESOURCEFACTORY

#include <framework/base/map.h>
#include <framework/base/log.h>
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
		// Resource creator
		class IResourceCreator
		{
		public:
			virtual CResourceSPtr Create(CInputStream &) pure;
			virtual int GetResourceClassId() pure;
		};

		template <typename TRESOURCE, typename TCREATOR>
		class TResourceCreator : public IResourceCreator
		{
		public:
			CResourceSPtr Create(CInputStream &Stream);
			int GetResourceClassId() { return TRESOURCE::GetResourceClassId(); }
		};

	public:
		template <typename TRESOURCE> 
		static TSharedPtr<TRESOURCE>	Create(CInputStream &); // Creates a resource from a stream
		static CResourceSPtr			Create(CInputStream &); // Creates a resource from a stream

		static void						AddCreator(const char *pFormat, IResourceCreator *pCreator);

	private:
		enum
		{
			MAX_RESOURCE_CREATORS = 64
		};

		struct SCreator
		{
			SCreator() : m_Format(0) { }

			int m_Format;
			TScopedPtr<IResourceCreator> m_Creator;
		};

		static int ms_NumCreators;
		static SCreator ms_Creators[MAX_RESOURCE_CREATORS];
	};

	// Contains weak references to all created resources of a specific type
	template <typename T>
	class TResourceCollection
	{
		typedef TMap< int, TWeakPtr<T> > ContainerType;	

	public:
		static void Clear();
		static void Add(int Hash, const TWeakPtr<T> &);
		static TSharedPtr<T> Get(int Hash);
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
		int Format = GetHash(Stream.GetFormat());

		// Make sure that the formats are the same
		for (int i = 0; i < ms_NumCreators; i++)
		{
			if (ms_Creators[i].m_Format == Format && ms_Creators[i].m_Creator->GetResourceClassId() == TRESOURCE::GetResourceClassId())
			{
				return ms_Creators[i].m_Creator->Create(Stream).template StaticCast<TRESOURCE>();
			}
		}

		return TSharedPtr<TRESOURCE>();
	}

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename TRESOURCE, typename TCREATOR>
	CResourceSPtr CResourceFactory::TResourceCreator<TRESOURCE, TCREATOR>::Create(CInputStream &Stream)
	{
		int Hash = Stream.GetHash();

		// Check if this resource already is created
		TSharedPtr<TRESOURCE> Resource = TResourceCollection<TRESOURCE>::Get(Hash);

		if (!Resource)
		{
			Resource = TCREATOR::CreateResource(Stream);

			if (Resource)
			{
				TResourceCollection<TRESOURCE>::Add(Hash, Resource);
				Resource->SetDebugFilename(Stream.GetDebugName());
			}
			else
			{
				CLog::Write("CResourceFactory: ERROR: Could not create resource '%s'\n", Stream.GetDebugName().GetPointer());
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
	void TResourceCollection<T>::Add(int Hash, const TWeakPtr<T> &Resource)
	{
		ms_Resources[Hash] = Resource;
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> TResourceCollection<T>::Get(int Hash)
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

#define FW_DECLARE_RESOURCE_CREATOR(ResourceClass, Format) \
	public: \
	typedef ResourceClass ResourceType; \
	static const char* GetResourceFormat() { return Format; } \
	static TSharedPtr<ResourceClass> CreateResource(CInputStream &);

#define FW_REGISTER_RESOURCE_CREATOR(Creator) \
	struct SResourceCreator_##Creator { \
		SResourceCreator_##Creator() {  \
			CResourceFactory::AddCreator(Creator::GetResourceFormat(), new CResourceFactory::TResourceCreator<Creator::ResourceType, Creator>()); \
		} \
	} ResourceCreator_##Creator; \
	void Reference_##Creator() { Creator *pTouched = 0x0; }

#endif
