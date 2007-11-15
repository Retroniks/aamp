// ----------------------------------------------------------------
// File: resourcecontainer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef ENGINE_RESOURCECONTAINER
#define ENGINE_RESOURCECONTAINER

#include <framework/base/base.h>
#include <framework/base/shared_ptr.h>

namespace NEngine
{
	class CResource
	{
	public:
		virtual bool Load(CInputStream &) pure;
	};

	// Container for reference counted resources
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
			int Hash = rStream.GetHash();

			// Search for loaded resource
			for (int i = 0; i < m_Resources.size(); i++)
			{
				if (m_Resources[i].m_Hash == Hash)
					return m_Resources[i].m_Resource;
			}

			// Load from stream
			T* pResource = new T;

			if (pResource->Load(rStream))
			{
				SResource r;
				r.m_Hash = Hash;
				r.m_Resource = TSharedPtr(pResource);

				m_Resources.Insert(r);

				return r.m_Resource;
			}

			SafeDelete(pResource);
			return TSharedPtr<T>();
		}

		void WipeExpired()
		{
			for (int i = 0; i < m_Resources.size(); i++)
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
