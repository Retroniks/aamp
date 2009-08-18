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
#include <framework/math/mat4.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CHashKey
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CHashKey
	{
	public:
		CHashKey() { }
		CHashKey(int32 Key) : m_Key(Key) { }
		CHashKey(const char *pStr) { m_Key = Hash32(pStr); }
		CHashKey(const CString &Str) { m_Key = Hash32(Str); }

		operator int ()										{ return m_Key; }
		operator int ()	const								{ return m_Key; }
		void operator = (const CHashKey &Other)				{ m_Key = Other.m_Key; }
		bool operator < (const CHashKey &Other)		const	{ return m_Key < Other.m_Key; }
		bool operator == (const CHashKey &Other)	const	{ return m_Key == Other.m_Key; }

	private:
		int32 m_Key;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVariant
	// Description: Variant value container
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
		bool 				GetValue(int8 &rValue) const;
		bool 				GetValue(int16 &rValue) const;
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
		EType				GetType()			const	{ return EType(m_Type); }

		void				operator = (const CVariant &);
		bool				operator == (const CVariant &) const;
		bool				operator != (const CVariant &) const;

	public:
		union
		{
			bool			m_Value_Bool;
			int32			m_Value_Int;
			fp32			m_Value_Float;
			fp32			m_Value_Vec2[2];
			fp32			m_Value_Vec3[3];
			fp32			m_Value_Vec4[4];
			fp32			m_Value_Mat4[16];
			char*			m_Value_pString;
		};

		EType				m_Type : 8;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TPropertyContainer
	// Description: Container with keys and values
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	class TPropertyContainer
	{
	public:
		typedef const TKey& KeyCRef;
		typedef typename TMap<TKey, CVariant*>::CIterator CVariantIterator;
		typedef typename TMap<TKey, CVariant*>::CConstIterator CConstVariantIterator;
		typedef typename TMap<TKey, TPropertyContainer*>::CIterator CContainerIterator;
		typedef typename TMap<TKey, TPropertyContainer*>::CConstIterator CConstContainerIterator;

	public:
		TPropertyContainer();
		TPropertyContainer(const TPropertyContainer &);
		~TPropertyContainer();

		void 							Clear();
		void 							SetVariant(KeyCRef Key, CVariant*);
		void 							SetContainer(KeyCRef Key, TPropertyContainer*);
		void 							RemoveVariant(KeyCRef Key);
		void 							RemoveContainer(KeyCRef Key);
		void 							RemoveAllContainers();
		void 							Join(const TPropertyContainer<TKey> &);

		bool 							IsVariantKeyUsed(KeyCRef Key)					const;
		bool 							IsContainerKeyUsed(KeyCRef Key) 				const;

		CVariant&						GetVariant(KeyCRef Key);
		const CVariant&					GetVariant(KeyCRef Key)							const;
		TPropertyContainer&				GetContainer(KeyCRef Key);
		const TPropertyContainer&		GetContainer(KeyCRef Key)						const;

		CVariantIterator				GetVariantIterator()									{ return m_Variants.GetIterator(); }
		CConstVariantIterator			GetVariantIterator()							const	{ return m_Variants.GetIterator(); }
		CContainerIterator				GetContainerIterator()									{ return m_Containers.GetIterator(); }
		CConstContainerIterator 		GetContainerIterator()							const	{ return m_Containers.GetIterator(); }

		int								GetNumVariants()								const	{ return m_Variants.GetSize(); }
		int								GetNumContainers()								const	{ return m_Containers.GetSize(); }
		bool							IsEmpty()										const	{ return m_Variants.IsEmpty() && m_Containers.IsEmpty(); }

		template <typename TValue> void SetValue(KeyCRef Key, const TValue &rValue);
		template <typename TValue> bool GetValue(KeyCRef Key, TValue &rValue)			const;
		template <typename TValue> bool ParseFlags(KeyCRef Key, TValue &rValue, const char **ppTbl, int BaseBit = 0) const;
		bool							GetValueAsString(KeyCRef Key, CString &rValue)	const;

		void operator = (const TPropertyContainer &);

	private:
		TMap<TKey, CVariant*> m_Variants;
		TMap<TKey, TPropertyContainer*> m_Containers;
	};

	// ----------------------------------------------------------------
	// Type definitions
	typedef TPropertyContainer<CHashKey>	CPropertyContainer;
	typedef TPropertyContainer<CString>		CStringPropertyContainer;

	// ----------------------------------------------------------------
	// Function declarations
	void ConvertStringPCToHashPC(const CStringPropertyContainer &In, CPropertyContainer &rOut);

	// ----------------------------------------------------------------
	// Function definitions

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
	void TPropertyContainer<TKey>::SetVariant(KeyCRef Key, CVariant *pVariant)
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
	void TPropertyContainer<TKey>::SetContainer(KeyCRef Key, TPropertyContainer *pContainer)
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
	void TPropertyContainer<TKey>::RemoveVariant(KeyCRef Key)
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
	void TPropertyContainer<TKey>::RemoveContainer(KeyCRef Key)
	{
		CContainerIterator It = m_Containers.Find(Key);

		if (It.IsValid())
			m_Containers.Remove(It);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveAllContainers
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	void TPropertyContainer<TKey>::RemoveAllContainers()
	{
		m_Containers.DeleteClear();
		m_Containers.ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsVariantKeyUsed
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool NFramework::TPropertyContainer<TKey>::IsVariantKeyUsed(KeyCRef Key) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		return It.IsValid();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsContainerKeyUsed
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool NFramework::TPropertyContainer<TKey>::IsContainerKeyUsed(KeyCRef Key) const
	{
		CConstContainerIterator It = m_Containers.Find(Key);
		return It.IsValid();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetVariant
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	CVariant& TPropertyContainer<TKey>::GetVariant(KeyCRef Key)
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
	const CVariant& TPropertyContainer<TKey>::GetVariant(KeyCRef Key) const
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
	TPropertyContainer<TKey>& TPropertyContainer<TKey>::GetContainer(KeyCRef Key)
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
	const TPropertyContainer<TKey>& TPropertyContainer<TKey>::GetContainer(KeyCRef Key) const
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
	void TPropertyContainer<TKey>::SetValue(KeyCRef Key, const TValue &rValue)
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
	bool TPropertyContainer<TKey>::GetValue(KeyCRef Key, TValue &rValue) const
	{
		CConstVariantIterator It = m_Variants.Find(Key);
		if (It.IsValid())
			return (*It)->GetValue(rValue);
		return false;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ParseFlags
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	template <typename TValue>
	bool TPropertyContainer<TKey>::ParseFlags(KeyCRef Key, TValue &rValue, const char **ppTbl, int BaseBit) const
	{
		CString Str;
		CString FlagStr;

		if (!GetValue(Key, Str))
			return false;

		for (int iChar = 0; iChar < Str.GetLength();)
		{
			// Get flag sign
			char Sign = Str[iChar++];
			if (Sign != '-' && Sign != '+')
				return false;

			// Get flag string
			FlagStr.Clear();
			while (iChar < Str.GetLength() && Str[iChar] != '-' && Str[iChar] != '+')
				FlagStr += Str[iChar++];

			// Find flag string in lookup table
			if (FlagStr == "All")
			{
				if (Sign == '+')
					rValue = ~0;
				else
					rValue = 0;
			}
			else
			{
				bool bFlagFound = false;
				for (int iTbl = 0; ppTbl[iTbl] != 0x0; iTbl++)
				{
					int BitValue = 1 << (BaseBit + iTbl);

					if (FlagStr == ppTbl[iTbl])
					{
						if (Sign == '+')
							rValue |= BitValue;
						else
							rValue &= ~BitValue;

						bFlagFound = true;
						break;
					}
				}

//				if (!bFlagFound)
//					F_TRACE("CPropertyContainer: Flag '%s' is not a valid flag\n", FlagStr.GetPtr());
			}
		}

		return true;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetValueAsString
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename TKey>
	bool TPropertyContainer<TKey>::GetValueAsString(KeyCRef Key, CString &rValue) const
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
				SetVariant(It.GetKey(), new CVariant(**It));
				++It;
			}
		}

		// Copy containers
		{
			CConstContainerIterator It = Other.GetContainerIterator();

			while (It.IsValid())
			{
				KeyCRef Key = It.GetKey();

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
