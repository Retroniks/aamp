// ----------------------------------------------------------------
// File: propertycontainer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PROPERTYCONTAINER
#define FRAMEWORK_PROPERTYCONTAINER

#include <framework/base/base.h>
#include <framework/base/hash.h>
#include <framework/base/map.h>

namespace NFramework
{
	struct KeyType
	{
		KeyType() { }
		KeyType(int Key) : m_Key(Key) { }
		KeyType(const char *pStr) { m_Key = GetHash(pStr); }

		operator int ()									{ return m_Key; }
		operator int ()	const							{ return m_Key; }
		void operator = (const KeyType &Other)			{ m_Key = Other.m_Key; }
		bool operator < (const KeyType &Other)	const	{ return m_Key < Other.m_Key; }
		bool operator == (const KeyType &Other)	const	{ return m_Key == Other.m_Key; }

		int m_Key;
	};

	// Key and value
	class CVariant
	{
	public:
		enum EValueType
		{
			T_UNASSIGNED,
			T_INT32,
			T_FLOAT32,
			T_STRING
		};

	public:
		CVariant();
		CVariant(const CVariant &);
		~CVariant();

		void		Clear();

		void		SetValue(int32 Value);
		void		SetValue(fp32 Value);
		void		SetValue(const char *pValue);

		bool 		GetValue(int32 &rValue) const;
		bool 		GetValue(fp32 &rValue) const;
		bool 		GetValue(const char *&rValue) const;

		void		operator = (const CVariant &);

	public:
		EValueType	m_ValueType : 8;

		union
		{
			int32	m_IntValue;
			fp32	m_FloatValue;
			char*	m_pStringValue;
		};
	};

	// Variants and sub-nodes
	class CPropertyContainer
	{
	public:
		typedef TMap<KeyType, CVariant*>::CIterator CVariantIterator;
		typedef TMap<KeyType, CVariant*>::CConstIterator CConstVariantIterator;
		typedef TMap<KeyType, CPropertyContainer*>::CIterator CContainerIterator;
		typedef TMap<KeyType, CPropertyContainer*>::CConstIterator CConstContainerIterator;

	public:
		CPropertyContainer();
		CPropertyContainer(const CPropertyContainer &);
		~CPropertyContainer();

		void Clear();
		void SetVariant(KeyType Key, CVariant*);
		void SetContainer(KeyType Key, CPropertyContainer*);
		void RemoveVariant(KeyType Key);
		void RemoveContainer(KeyType Key);

		CVariant&					GetVariant(KeyType Key);
		CPropertyContainer&			GetContainer(KeyType Key);
		const CVariant&				GetVariant(KeyType Key)		const;
		const CPropertyContainer&	GetContainer(KeyType Key)	const;
		CVariantIterator			GetVariantIterator()				{ return m_Variants.GetIterator(); }
		CConstVariantIterator		GetVariantIterator()		const	{ return m_Variants.GetIterator(); }
		CContainerIterator			GetContainerIterator()				{ return m_Containers.GetIterator(); }
		CConstContainerIterator 	GetContainerIterator()		const	{ return m_Containers.GetIterator(); }

		template <typename T> void SetValue(KeyType Key, const T &rValue);
		template <typename T> void GetValue(KeyType Key, T &rValue) const;

		void operator = (const CPropertyContainer &);

	private:
		TMap<KeyType, CVariant*> m_Variants;
		TMap<KeyType, CPropertyContainer*> m_Containers;
	};

	// ----------------------------------------------------------------
	// Name:		SetValue
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void CPropertyContainer::SetValue(KeyType Key, const T &rValue)
	{
		CVariant *pVariant = new CVariant;
		pVariant->SetValue(rValue);
		SetVariant(Key, pVariant);
	}

	// ----------------------------------------------------------------
	// Name:		GetValue
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void CPropertyContainer::GetValue(KeyType Key, T &rValue) const
	{
		CConstVariantIterator it = m_Variants.Find(Key);
		if (it.IsValid())
			it->GetValue(rValue);
	}
}

#endif
