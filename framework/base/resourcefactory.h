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

namespace NFramework
{
	class CInputStream;

	// Resource factory
	class CResourceFactory
	{
		class IResourceCreator;

		// Creator struct
		struct SCreator
		{
			SCreator() : m_Format(0), m_pCreator(0x0) { }
			SCreator(int Format, IResourceCreator *pCreator) : m_Format(Format), m_pCreator(pCreator) { }

			int m_Format;
			IResourceCreator* m_pCreator;
		};

	public:
		// Resource creator
		class IResourceCreator
		{
		public:
			virtual CSharedResourcePtr Create(CInputStream &) pure;
			virtual int GetResourceClassId() pure;
		};

		template <typename TRESOURCE, typename TCREATOR>
		class TResourceCreator : public IResourceCreator
		{
		public:
			CSharedResourcePtr Create(CInputStream &Stream);
			int GetResourceClassId() { return TRESOURCE::GetResourceClassId(); }
		};

	public:
		template <typename TRESOURCE> 
		static TSharedPtr<TRESOURCE>	Create(CInputStream &); // Creates a resource from a stream
		static CSharedResourcePtr		Create(CInputStream &); // Creates a resource from a stream

		static void						AddCreator(const char *pFormat, IResourceCreator *pCreator);

	private:
		enum
		{
			MAX_RESOURCE_CREATORS = 64
		};

		static int ms_NumCreators;
		static SCreator ms_Creators[MAX_RESOURCE_CREATORS];
	};

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename TRESOURCE>
	TSharedPtr<TRESOURCE> NFramework::CResourceFactory::Create(CInputStream &Stream)
	{
		int Format = GetHash(Stream.GetFormat());

		// Make sure that the formats are the same
		for (int i = 0; i < ms_NumCreators; i++)
		{
			if (ms_Creators[i].m_Format == Format &&
				ms_Creators[i].m_pCreator->GetResourceClassId() == TRESOURCE::GetResourceClassId())
			{
				return ms_Creators[i].m_pCreator->Create(Stream).StaticCast<TRESOURCE>();
			}
		}

		return TSharedPtr<TRESOURCE>();
	}

	// ----------------------------------------------------------------
	// Name:		Create
	// Description: None
	// ----------------------------------------------------------------
	template <typename TRESOURCE, typename TCREATOR>
	NFramework::CSharedResourcePtr NFramework::CResourceFactory::TResourceCreator<TRESOURCE, TCREATOR>::Create(CInputStream &Stream)
	{
		int Hash = Stream.GetHash();

		// Check if this resource already is created
		TSharedPtr<TRESOURCE> Resource = TResourceCollection<TRESOURCE>::Get(Hash);

		if (!Resource)
		{
			Resource = TCREATOR::CreateResource(Stream);

			if (Resource)
				TResourceCollection<TRESOURCE>::Add(Hash, Resource);
		}

		return Resource.StaticCast<CResource>();
	}



	// Contains Weak references to all created resources of a specific type
	template <typename T>
	class TResourceCollection
	{
	public:
		static void Clear();
		static void Add(int Hash, const TWeakPtr<T> &);
		static TSharedPtr<T> Get(int Hash);
		static TSharedPtr<T> Get(const char *pFilename);
		static TSharedPtr<T> Get(const CString &Filename);

	private:
		static TMap< int, TWeakPtr<T> > ms_Resources;
	};

	// ----------------------------------------------------------------
	// Name:		Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TResourceCollection<T>::Clear()
	{
		ms_Resources.Clear();
	}

	// ----------------------------------------------------------------
	// Name:		Add
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TResourceCollection<T>::Add(int Hash, const TWeakPtr<T> &Resource)
	{
		ms_Resources[Hash] = Resource;
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> NFramework::TResourceCollection<T>::Get(int Hash)
	{
		TMap<int, TWeakPtr<T>>::CIterator It = ms_Resources.Find(Hash);

		if (It.IsValid() && !(*It).Expired())
			return (*It).Lock();

		return TSharedPtr<T>();
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> NFramework::TResourceCollection<T>::Get(const char *pFilename)
	{
		return Get(GetHash(pFilename));
	}

	// ----------------------------------------------------------------
	// Name:		Get
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> NFramework::TResourceCollection<T>::Get(const CString &Filename)
	{
		return Get(GetHash(Filename));
	}
}

#define DEFINE_RESOURCE_CLASS(Class) \
	template <> NFramework::TMap< int, NFramework::TWeakPtr<Class> > NFramework::TResourceCollection<Class>::ms_Resources

#define DECLARE_RESOURCE_CREATOR(ResourceClass, Format) \
	public: \
	typedef ResourceClass ResourceType; \
	static const char* GetResourceFormat() { return Format; } \
	static TSharedPtr<ResourceClass> CreateResource(CInputStream &);

#define REGISTER_RESOURCE_CREATOR(Creator) \
	struct SResourceCreator_##Creator { \
		SResourceCreator_##Creator() {  \
			NFramework::CResourceFactory::AddCreator(Creator::GetResourceFormat(), new NFramework::CResourceFactory::TResourceCreator<Creator::ResourceType, Creator>()); \
		} \
	} ResourceCreator_##Creator; \
	void Touch_##Creator() { Creator *pTouched = 0x0; }

#endif
