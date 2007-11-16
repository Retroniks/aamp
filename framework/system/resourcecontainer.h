// ----------------------------------------------------------------
// File: resourcecontainer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef ENGINE_RESOURCECONTAINER
#define ENGINE_RESOURCECONTAINER

#include <framework/base/vector.h>
#include <framework/base/shared_ptr.h>

namespace NFramework
{
	class CInputStream;

	class IResource
	{
	public:
		virtual bool Load(CInputStream &) pure;
	};

	// Container for reference counted resources
	template <typename T>
	class TResourceContainer
	{
		struct SResource
		{
			int m_Hash;
			TWeakPtr<T> m_Resource;
		};

	public:
		TSharedPtr<T> Load(CInputStream &rStream)
		{
			int Hash = 0;//rStream.GetHash();

			// Search for loaded resource
			for (int i = 0; i < m_Resources.GetLength(); i++)
			{
				if (m_Resources[i].m_Hash == Hash)
					return m_Resources[i].m_Resource.Lock();
			}

			// Load from stream
			TSharedPtr<T> Resource(new T);

			if (Resource->Load(rStream))
			{
				SResource r;
				r.m_Hash = Hash;
				r.m_Resource = Resource;

				m_Resources.InsertLast(r);

				return Resource;
			}

			return TSharedPtr<T>();
		}

		void WipeExpired()
		{
			for (int i = 0; i < m_Resources.GetLength(); i++)
			{
				if (m_Resources[i].m_Resource.IsExpired())
					m_Resources.EraseByIndex(i--);
			}
		}

	private:
		TVector<SResource> m_Resources;
	};
}

#endif
