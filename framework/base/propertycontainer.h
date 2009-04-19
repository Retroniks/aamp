// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertycontainer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_PROPERTYCONTAINER
#define FRAMEWORK_PROPERTYCONTAINER

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/map.h>
#include <framework/base/string.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>

F_PROTOTYPE_CLASS0(mat4);

namespace NFramework
{
	// Integer wrapper class
	class CHashKey
	{
	public:
		CHashKey() { }
		CHashKey(int Key) : m_Key(Key) { }
		CHashKey(const char *pStr) { m_Key = GetHash(pStr); }
		CHashKey(const CString &Str) { m_Key = GetHash(Str); }

		operator int ()										{ return m_Key; }
		operator int ()	const								{ return m_Key; }
		void operator = (const CHashKey &Other)				{ m_Key = Other.m_Key; }
		bool operator < (const CHashKey &Other)		const	{ return m_Key < Other.m_Key; }
		bool operator == (const CHashKey &Other)	const	{ return m_Key == Other.m_Key; }

	private:
		int32 m_Key;
	};

	// Key and value
	class CVariant
	{
	public:
		enum EType
		{
			T_UNASSIGNED,
			T_BOOL,
			T_INT32,
			T_FLOAT32,
			T_VEC2,
			T_VEC3,
			T_VEC4,
			T_MAT4,
			T_STRING,
			T_MAX_TYPES
		};

	public:
		CVariant();
		CVariant(const CVariant &);
		~CVariant();

		void				Clear();

		void				SetValue(bool bValue);
		void				SetValue(int32 Value);
		void				SetValue(fp32 Value);
		void				SetValue(const vec2 &Value);
		void				SetValue(const vec3 &Value);
		void				SetValue(const vec4 &Value);
		void				SetValue(const mat4 &Value);
		void				SetValue(const ivec2 &Value);
		void				SetValue(const ivec3 &Value);
		void				SetValue(const ivec4 &Value);
		void				SetValue(const char *pValue);
		void				SetValue(const CString &Value);
		bool				SetValue(EType, const CString &);

		bool				GetValue(bool &rValue) const;
		bool 				GetValue(int32 &rValue) const;
		bool 				GetValue(fp32 &rValue) const;
		bool				GetValue(vec2 &rValue) const;
		bool				GetValue(vec3 &rValue) const;
		bool				GetValue(vec4 &rValue) const;
		bool				GetValue(mat4 &rValue) const;
		bool				GetValue(ivec2 &rValue) const;
		bool				GetValue(ivec3 &rValue) const;
		bool				GetValue(ivec4 &rValue) const;
		bool 				GetValue(const char *&rValue) const;
		bool				GetValue(CString &rValue) const;

		const char*			GetTypeAsString() const;
		bool				GetValueAsString(CString &rValue) const;
		static EType		GetTypeFromString(const CString &);

		bool				IsType(EType Type)	const	{ return m_Type == Type; }
		EType				GetType()			const	{ return m_Type; }

		void				operator = (const CVariant &);


	public:
		EType				m_Type : 8;

		union
		{
			bool			m_BoolValue;
			int32			m_IntValue;
			fp32			m_FloatValue;
			char*			m_pStringValue;
			fp32			m_Vec2Value[2];
			fp32			m_Vec3Value[3];
			fp32			m_Vec4Value[4];
			fp32			m_Mat4Value[16];
		};
	};

	// Contains variants and child containers
	template <typename TKey>
	class TPropertyContainer
	{
	public:
		typedef const TKey &KeyType;
		typedef typename TMap<TKey, CVariant*>::CIterator CVariantIterator;
		typedef typename TMap<TKey, CVariant*>::CConstIterator CConstVariantIterator;
		typedef typename TMap<TKey, TPropertyContainer*>::CIterator CContainerIterator;
		typedef typename TMap<TKey, TPropertyContainer*>::CConstIterator CConstContainerIterator;

	public:
		TPropertyContainer();
		TPropertyContainer(const TPropertyContainer &);
		~TPropertyContainer();

		void 							Clear();
		void 							SetVariant(const TKey &Key, CVariant*);
		void 							SetContainer(const TKey &Key, TPropertyContainer*);
		void 							RemoveVariant(const TKey &Key);
		void 							RemoveContainer(const TKey &Key);
		void 							RemoveAllContainers();
		void 							Join(const TPropertyContainer<TKey> &);

		bool 							IsVariantKeyUsed(const TKey &Key)					const;
		bool 							IsContainerKeyUsed(const TKey &Key) 				const;

		CVariant&						GetVariant(const TKey &Key);
		const CVariant&					GetVariant(const TKey &Key)							const;
		TPropertyContainer&				GetContainer(const TKey &Key);
		const TPropertyContainer&		GetContainer(const TKey &Key)						const;

		CVariantIterator				GetVariantIterator()										{ return m_Variants.GetIterator(); }
		CConstVariantIterator			GetVariantIterator()								const	{ return m_Variants.GetIterator(); }
		CContainerIterator				GetContainerIterator()										{ return m_Containers.GetIterator(); }
		CConstContainerIterator 		GetContainerIterator()								const	{ return m_Containers.GetIterator(); }

		int								GetNumVariants()									const	{ return m_Variants.GetSize(); }
		int								GetNumContainers()									const	{ return m_Containers.GetSize(); }
		bool							IsEmpty()											const	{ return m_Variants.IsEmpty() && m_Containers.IsEmpty(); }

		template <typename TValue> void SetValue(const TKey &Key, const TValue &rValue);
		template <typename TValue> bool GetValue(const TKey &Key, TValue &rValue)			const;
		bool							GetValueAsString(const TKey &Key, CString &rValue)	const;

		void operator = (const TPropertyContainer &);

	private:
		TMap<TKey, CVariant*> m_Variants;
		TMap<TKey, TPropertyContainer*> m_Containers;
	};

	//
	// Type definitions
	//
	typedef TPropertyContainer<CHashKey>	CPropertyContainer;
	typedef TPropertyContainer<CString>		CStringPropertyContainer;

	//
	// Function declarations
	//
	void ConvertStrContainerToHashContainer(const CStringPropertyContainer &In, CPropertyContainer &rOut);

	//
	// Function definitions
	//
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TPropertyContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	TPropertyContainer<TKey>::TPropertyContainer()
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TPropertyContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	TPropertyContainer<TKey>::TPropertyContainer(const TPropertyContainer &Other)
	{
		*this = Other;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~TPropertyContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	TPropertyContainer<TKey>::~TPropertyContainer()
	{
		Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::Clear()
	{
		m_Variants.DeleteClear();
		m_Containers.DeleteClear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SetVariant
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::SetVariant(const TKey &Key, CVariant *pVariant)
	{
		CVariantIterator It = m_Variants.Find(Key);

		if (It.IsValid())
		{
			delete *It;
			*It = pVariant;
		}
		else
			m_Variants[Key] = pVariant;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SetContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::SetContainer(const TKey &Key, TPropertyContainer *pContainer)
	{
		CContainerIterator It = m_Containers.Find(Key);

		if (It.IsValid())
		{
			delete *It;
			*It = pContainer;
		}
		else
			m_Containers[Key] = pContainer;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveVariant
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::RemoveVariant(const TKey &Key)
	{
		CVariantIterator It = m_Variants.Find(Key);

		if (It.IsValid())
			m_Variants.Remove(It);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::RemoveContainer(const TKey &Key)
	{
		CContainerIterator It = m_Containers.Find(Key);

		if (It.IsValid())
			m_Containers.Remove(It);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		RemoveAllContainers
	// Description: None
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::RemoveAllContainers()
	{
		m_Containers.ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsVariantKeyUsed
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool NFramework::TPropertyContainer<TKey>::IsVariantKeyUsed(const TKey &Key) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		return It.IsValid();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsContainerKeyUsed
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool NFramework::TPropertyContainer<TKey>::IsContainerKeyUsed(const TKey &Key) const
	{
		CConstContainerIterator It = m_Containers.Find(Key);
		return It.IsValid();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetVariant
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	CVariant& TPropertyContainer<TKey>::GetVariant(const TKey &Key)
	{
		CVariantIterator It = m_Variants.Find(Key);
		if (It.IsValid())
			return **It;

		static CVariant EmptyVariant;
		EmptyVariant = CVariant();
		return EmptyVariant;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetVariant
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	const CVariant& TPropertyContainer<TKey>::GetVariant(const TKey &Key) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		if (It.IsValid())
			return **It;

		CVariant *pEmptyVariant = new CVariant;
		SetVariant(Key, pEmptyVariant);
		return *pEmptyVariant;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	TPropertyContainer<TKey>& TPropertyContainer<TKey>::GetContainer(const TKey &Key)
	{
		CContainerIterator It = m_Containers.Find(Key);
		if (It.IsValid())
			return **It;

		TPropertyContainer<TKey> *pEmptyContainer = new TPropertyContainer<TKey>;
		SetContainer(Key, pEmptyContainer);
		return *pEmptyContainer;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	const TPropertyContainer<TKey>& TPropertyContainer<TKey>::GetContainer(const TKey &Key) const
	{
		CConstContainerIterator It = m_Containers.Find(Key);
		if (It.IsValid())
			return **It;

		static TPropertyContainer<TKey> EmptyContainer;
		return EmptyContainer;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::operator = (const TPropertyContainer<TKey> &Other)
	{
		Clear();

		// Copy variants
		CConstVariantIterator VariantIt = Other.m_Variants.GetIterator();

		while (VariantIt.IsValid())
		{
			CVariant *pVariantCopy = new CVariant(**VariantIt);
			SetVariant(VariantIt.GetKey(), pVariantCopy);
			++VariantIt;
		}

		// Copy containers
		CConstContainerIterator ContainerIt = Other.m_Containers.GetIterator();

		while (ContainerIt.IsValid())
		{
			TPropertyContainer<TKey>* pContainerCopy = new TPropertyContainer<TKey>(**ContainerIt);
			SetContainer(ContainerIt.GetKey(), pContainerCopy);
			++ContainerIt;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SetValue
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	template <typename TValue>
	void TPropertyContainer<TKey>::SetValue(const TKey &Key, const TValue &rValue)
	{
		CVariant *pVariant = new CVariant;
		pVariant->SetValue(rValue);
		SetVariant(Key, pVariant);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetValue
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	template <typename TValue>
	bool TPropertyContainer<TKey>::GetValue(const TKey &Key, TValue &rValue) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		if (It.IsValid())
			return (*It)->GetValue(rValue);
		return false;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetValueAsString
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool TPropertyContainer<TKey>::GetValueAsString(const TKey &Key, CString &rValue) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		if (It.IsValid())
			return (*It)->GetValueAsString(rValue);
		return false;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Join
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::Join(const TPropertyContainer<TKey> &Other)
	{
		// Copy variants
		{
			CConstVariantIterator It = Other.GetVariantIterator();

			while (It.IsValid())
			{
				if (!IsVariantKeyUsed(It.GetKey()))
					SetVariant(It.GetKey(), new CVariant(**It));

				++It;
			}
		}

		// Copy containers
		{
			CConstContainerIterator It = Other.GetContainerIterator();

			while (It.IsValid())
			{
				const TKey &Key = It.GetKey();

				if (IsContainerKeyUsed(Key))
					GetContainer(Key).Join(**It);
				else
					SetContainer(Key, new TPropertyContainer<TKey>(**It));

				++It;
			}
		}
	}
}

#endif
