// ----------------------------------------------------------------
// File: treemap.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FTreeMap
// Description:	Ordered map container using a red-black tree.
//				Elements are kept sorted by key and iterated in order.
//				O(log n) insert/remove/lookup with balanced tree
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
class FTreeMap
{
	enum class LColor : uint8
	{
		RED,
		BLACK
	};

	// ----------------------------------------------------------------
	// Struct:		LNode
	// Description:	Node in a red-black tree
	// ----------------------------------------------------------------
	struct LNode
	{
		LNode() : m_pLeft(nullptr), m_pRight(nullptr), m_pParent(nullptr), m_Color(LColor::RED) { }
		LNode(const TKey& Key, const TValue& Value) : m_Key(Key), m_Value(Value), m_pLeft(nullptr), m_pRight(nullptr), m_pParent(nullptr), m_Color(LColor::RED) { }

		TKey m_Key;
		TValue m_Value;
		LNode* m_pLeft;
		LNode* m_pRight;
		LNode* m_pParent;
		LColor m_Color;
	};

public:
	using LKeyType = TKey;
	using LValueType = TValue;

	// Iterator
	class LIterator
	{
		friend class FTreeMap;

	public:
		LIterator() : m_pNode(nullptr), m_pTree(nullptr) { }
		LIterator(LNode* pNode, const FTreeMap* pTree) : m_pNode(pNode), m_pTree(pTree) { }

		F_INLINE void operator ++ ();
		F_INLINE bool operator == (const LIterator& Other) const { return m_pNode == Other.m_pNode; }
		F_INLINE bool operator != (const LIterator& Other) const { return m_pNode != Other.m_pNode; }
		F_INLINE TValue& operator * () const { F_ASSERT(IsValid()); return m_pNode->m_Value; }
		F_INLINE TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pNode->m_Value; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pNode->m_Key; }
		F_INLINE bool IsValid() const { return m_pNode != nullptr; }

	private:
		LNode* m_pNode;
		const FTreeMap* m_pTree;
	};

	// Const iterator
	class LConstIterator
	{
		friend class FTreeMap;

	public:
		LConstIterator() : m_pNode(nullptr), m_pTree(nullptr) { }
		LConstIterator(const LIterator& It) : m_pNode(It.m_pNode), m_pTree(It.m_pTree) { }
		LConstIterator(const LNode* pNode, const FTreeMap* pTree) : m_pNode(pNode), m_pTree(pTree) { }

		F_INLINE void operator ++ ();
		F_INLINE bool operator == (const LConstIterator& Other) const { return m_pNode == Other.m_pNode; }
		F_INLINE bool operator != (const LConstIterator& Other) const { return m_pNode != Other.m_pNode; }
		F_INLINE const TValue& operator * () const { F_ASSERT(IsValid()); return m_pNode->m_Value; }
		F_INLINE const TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pNode->m_Value; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pNode->m_Key; }
		F_INLINE bool IsValid() const { return m_pNode != nullptr; }

	private:
		const LNode* m_pNode;
		const FTreeMap* m_pTree;
	};

public:
	// Constructs an empty tree map
	FTreeMap() : m_pRoot(nullptr), m_nSize(0) { }
	// Constructs a copy of another tree map
	FTreeMap(const FTreeMap<TKey, TValue>& Other);
	// Constructs from a rvalue reference
	FTreeMap(FTreeMap<TKey, TValue>&& rOther) noexcept;
	// Destructor
	~FTreeMap() { Clear(); }

	// Clear map and deallocate memory
	void Clear();
	// Clear map, delete all values and deallocate memory
	void DeleteClear();
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Size) { (void)Size; /* No-op for tree */ }
	// Inserts a key-value pair or replaces value if key already exists
	void Insert(const TKey& Key, const TValue& Value);
	// Removes an element by key
	bool Remove(const TKey& Key);
	// Removes an element by iterator
	LIterator Remove(const LIterator& It);
	// Finds an element by key
	LIterator Find(const TKey& Key);
	// Finds an element by key
	LConstIterator Find(const TKey& Key) const;
	// Returns an iterator to the first element
	F_INLINE LIterator GetIterator() { return LIterator(InternalFindMin(m_pRoot), this); }
	// Returns a const iterator to the first element
	F_INLINE LConstIterator GetIterator() const { return LConstIterator(InternalFindMin(m_pRoot), this); }
	// Returns the number of elements in the map
	F_INLINE int GetNum() const { return m_nSize; }
	// Returns true if map is empty
	F_INLINE bool IsEmpty() const { return m_nSize == 0; }
	// Returns true if the specified key is used
	F_INLINE bool IsKeyUsed(const TKey& Key) const { return Find(Key).IsValid(); }

	// Access operator
	TValue& operator [] (const TKey& Key);
	// Const access operator - asserts if key does not exist
	const TValue& operator [] (const TKey& Key) const;
	// Copies the content of another map structure
	void operator = (const FTreeMap<TKey, TValue>& Other);
	// Moves the content from another map structure
	void operator = (FTreeMap<TKey, TValue>&& rOther) noexcept;
	// Equality comparison
	bool operator == (const FTreeMap<TKey, TValue>&) const;
	// Inequality comparison
	bool operator != (const FTreeMap<TKey, TValue>& Other) const { return !(*this == Other); }

	// Deserialize
	template <typename T0, typename T1> friend FReader& operator >> (FReader&, FTreeMap<T0, T1>&);
	// Serialize
	template <typename T0, typename T1> friend FWriter& operator << (FWriter&, const FTreeMap<T0, T1>&);

	// Standard begin/end iterators
	F_INLINE LIterator begin() { return LIterator(InternalFindMin(m_pRoot), this); }
	F_INLINE LIterator end() { return LIterator(nullptr, this); }
	F_INLINE LConstIterator begin() const { return LConstIterator(InternalFindMin(m_pRoot), this); }
	F_INLINE LConstIterator end() const { return LConstIterator(nullptr, this); }

private:
	// Red-Black tree operations
	void InternalRotateLeft(LNode* pNode);
	void InternalRotateRight(LNode* pNode);
	void InternalFixInsert(LNode* pNode);
	void InternalFixRemove(LNode* pNode, LNode* pParent);
	void InternalTransplant(LNode* pOld, LNode* pNew);
	LNode* InternalFindNode(const TKey& Key) const;
	static LNode* InternalFindMin(LNode* pNode);
	static LNode* InternalFindMax(LNode* pNode);
	static LNode* InternalFindSuccessor(LNode* pNode);
	void InternalClearRecursive(LNode* pNode);
	LNode* InternalCopyRecursive(const LNode* pNode, LNode* pParent);

private:
	LNode* m_pRoot;
	int m_nSize;
};

// ----------------------------------------------------------------
// Function:	operator ++
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::LIterator::operator ++ ()
{
	F_ASSERT(IsValid());
	m_pNode = FTreeMap::InternalFindSuccessor(m_pNode);
}

// ----------------------------------------------------------------
// Function:	operator ++
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::LConstIterator::operator ++ ()
{
	F_ASSERT(IsValid());
	m_pNode = FTreeMap::InternalFindSuccessor(const_cast<LNode*>(m_pNode));
}

// ----------------------------------------------------------------
// Function:	FTreeMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::FTreeMap(const FTreeMap<TKey, TValue>& Other)
	: m_pRoot(nullptr), m_nSize(0)
{
	operator = (Other);
}

// ----------------------------------------------------------------
// Function:	FTreeMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::FTreeMap(FTreeMap<TKey, TValue>&& rOther) noexcept
	: m_pRoot(rOther.m_pRoot), m_nSize(rOther.m_nSize)
{
	rOther.m_pRoot = nullptr;
	rOther.m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::Clear()
{
	InternalClearRecursive(m_pRoot);
	m_pRoot = nullptr;
	m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	DeleteClear
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::DeleteClear()
{
	// Traverse tree and delete values
	if (m_pRoot)
	{
		for (auto It = begin(); It != end(); ++It)
			delete *It;
	}
	Clear();
}

// ----------------------------------------------------------------
// Function:	Insert
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::Insert(const TKey& Key, const TValue& Value)
{
	(*this)[Key] = Value;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
bool FTreeMap<TKey, TValue>::Remove(const TKey& Key)
{
	LNode* pNode = InternalFindNode(Key);
	if (!pNode)
		return false;

	LNode* pReplace = pNode;
	LNode* pChild = nullptr;
	LColor OriginalColor = pReplace->m_Color;

	if (!pNode->m_pLeft)
	{
		pChild = pNode->m_pRight;
		InternalTransplant(pNode, pNode->m_pRight);
	}
	else if (!pNode->m_pRight)
	{
		pChild = pNode->m_pLeft;
		InternalTransplant(pNode, pNode->m_pLeft);
	}
	else
	{
		pReplace = InternalFindMin(pNode->m_pRight);
		OriginalColor = pReplace->m_Color;
		pChild = pReplace->m_pRight;

		if (pReplace->m_pParent == pNode)
		{
			if (pChild)
				pChild->m_pParent = pReplace;
		}
		else
		{
			InternalTransplant(pReplace, pReplace->m_pRight);
			pReplace->m_pRight = pNode->m_pRight;
			pReplace->m_pRight->m_pParent = pReplace;
		}

		InternalTransplant(pNode, pReplace);
		pReplace->m_pLeft = pNode->m_pLeft;
		pReplace->m_pLeft->m_pParent = pReplace;
		pReplace->m_Color = pNode->m_Color;
	}

	delete pNode;
	--m_nSize;

	if (OriginalColor == LColor::BLACK && pChild)
		InternalFixRemove(pChild, pChild->m_pParent);

	return true;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LIterator FTreeMap<TKey, TValue>::Remove(const LIterator& It)
{
	F_ASSERT(It.IsValid());

	LNode* pNext = InternalFindSuccessor(const_cast<LNode*>(It.m_pNode));
	Remove(It.m_pNode->m_Key);

	return LIterator(pNext, this);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LIterator FTreeMap<TKey, TValue>::Find(const TKey& Key)
{
	return LIterator(InternalFindNode(Key), this);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LConstIterator FTreeMap<TKey, TValue>::Find(const TKey& Key) const
{
	return LConstIterator(InternalFindNode(Key), this);
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
TValue& FTreeMap<TKey, TValue>::operator [] (const TKey& Key)
{
	LNode* pNode = InternalFindNode(Key);
	if (pNode)
		return pNode->m_Value;

	// Insert new node
	LNode* pNew = new LNode(Key, TValue());
	++m_nSize;

	if (!m_pRoot)
	{
		m_pRoot = pNew;
		m_pRoot->m_Color = LColor::BLACK;
		return pNew->m_Value;
	}

	LNode* pCurrent = m_pRoot;
	LNode* pParent = nullptr;

	while (pCurrent)
	{
		pParent = pCurrent;
		if (Key < pCurrent->m_Key)
			pCurrent = pCurrent->m_pLeft;
		else
			pCurrent = pCurrent->m_pRight;
	}

	pNew->m_pParent = pParent;
	if (Key < pParent->m_Key)
		pParent->m_pLeft = pNew;
	else
		pParent->m_pRight = pNew;

	InternalFixInsert(pNew);

	return pNew->m_Value;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
const TValue& FTreeMap<TKey, TValue>::operator [] (const TKey& Key) const
{
	LNode* pNode = InternalFindNode(Key);
	F_ASSERT_MSG(pNode, "Key not found in tree map");
	return pNode->m_Value;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::operator = (const FTreeMap<TKey, TValue>& Other)
{
	if (this == &Other)
		return;

	Clear();

	if (Other.m_pRoot)
	{
		m_pRoot = InternalCopyRecursive(Other.m_pRoot, nullptr);
		m_nSize = Other.m_nSize;
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::operator = (FTreeMap<TKey, TValue>&& rOther) noexcept
{
	if (this == &rOther)
		return;

	Clear();

	m_pRoot = rOther.m_pRoot;
	m_nSize = rOther.m_nSize;

	rOther.m_pRoot = nullptr;
	rOther.m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
bool FTreeMap<TKey, TValue>::operator == (const FTreeMap<TKey, TValue>& Other) const
{
	if (m_nSize != Other.m_nSize)
		return false;

	auto It1 = begin();
	auto It2 = Other.begin();

	while (It1 != end() && It2 != Other.end())
	{
		if (It1.GetKey() != It2.GetKey() || *It1 != *It2)
			return false;
		++It1;
		++It2;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	InternalRotateLeft
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalRotateLeft(LNode* pNode)
{
	LNode* pRight = pNode->m_pRight;
	pNode->m_pRight = pRight->m_pLeft;

	if (pRight->m_pLeft)
		pRight->m_pLeft->m_pParent = pNode;

	pRight->m_pParent = pNode->m_pParent;

	if (!pNode->m_pParent)
		m_pRoot = pRight;
	else if (pNode == pNode->m_pParent->m_pLeft)
		pNode->m_pParent->m_pLeft = pRight;
	else
		pNode->m_pParent->m_pRight = pRight;

	pRight->m_pLeft = pNode;
	pNode->m_pParent = pRight;
}

// ----------------------------------------------------------------
// Function:	InternalRotateRight
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalRotateRight(LNode* pNode)
{
	LNode* pLeft = pNode->m_pLeft;
	pNode->m_pLeft = pLeft->m_pRight;

	if (pLeft->m_pRight)
		pLeft->m_pRight->m_pParent = pNode;

	pLeft->m_pParent = pNode->m_pParent;

	if (!pNode->m_pParent)
		m_pRoot = pLeft;
	else if (pNode == pNode->m_pParent->m_pRight)
		pNode->m_pParent->m_pRight = pLeft;
	else
		pNode->m_pParent->m_pLeft = pLeft;

	pLeft->m_pRight = pNode;
	pNode->m_pParent = pLeft;
}

// ----------------------------------------------------------------
// Function:	InternalFixInsert
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalFixInsert(LNode* pNode)
{
	while (pNode != m_pRoot && pNode->m_pParent->m_Color == LColor::RED)
	{
		if (pNode->m_pParent == pNode->m_pParent->m_pParent->m_pLeft)
		{
			LNode* pUncle = pNode->m_pParent->m_pParent->m_pRight;
			if (pUncle && pUncle->m_Color == LColor::RED)
			{
				pNode->m_pParent->m_Color = LColor::BLACK;
				pUncle->m_Color = LColor::BLACK;
				pNode->m_pParent->m_pParent->m_Color = LColor::RED;
				pNode = pNode->m_pParent->m_pParent;
			}
			else
			{
				if (pNode == pNode->m_pParent->m_pRight)
				{
					pNode = pNode->m_pParent;
					InternalRotateLeft(pNode);
				}
				pNode->m_pParent->m_Color = LColor::BLACK;
				pNode->m_pParent->m_pParent->m_Color = LColor::RED;
				InternalRotateRight(pNode->m_pParent->m_pParent);
			}
		}
		else
		{
			LNode* pUncle = pNode->m_pParent->m_pParent->m_pLeft;
			if (pUncle && pUncle->m_Color == LColor::RED)
			{
				pNode->m_pParent->m_Color = LColor::BLACK;
				pUncle->m_Color = LColor::BLACK;
				pNode->m_pParent->m_pParent->m_Color = LColor::RED;
				pNode = pNode->m_pParent->m_pParent;
			}
			else
			{
				if (pNode == pNode->m_pParent->m_pLeft)
				{
					pNode = pNode->m_pParent;
					InternalRotateRight(pNode);
				}
				pNode->m_pParent->m_Color = LColor::BLACK;
				pNode->m_pParent->m_pParent->m_Color = LColor::RED;
				InternalRotateLeft(pNode->m_pParent->m_pParent);
			}
		}
	}
	m_pRoot->m_Color = LColor::BLACK;
}

// ----------------------------------------------------------------
// Function:	InternalFixRemove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalFixRemove(LNode* pNode, LNode* pParent)
{
	while (pNode != m_pRoot && (!pNode || pNode->m_Color == LColor::BLACK))
	{
		if (!pParent)
			break;

		if (pNode == pParent->m_pLeft)
		{
			LNode* pSibling = pParent->m_pRight;
			if (pSibling && pSibling->m_Color == LColor::RED)
			{
				pSibling->m_Color = LColor::BLACK;
				pParent->m_Color = LColor::RED;
				InternalRotateLeft(pParent);
				pSibling = pParent->m_pRight;
			}

			if (!pSibling)
				break;

			if ((!pSibling->m_pLeft || pSibling->m_pLeft->m_Color == LColor::BLACK) && (!pSibling->m_pRight || pSibling->m_pRight->m_Color == LColor::BLACK))
			{
				pSibling->m_Color = LColor::RED;
				pNode = pParent;
				pParent = pNode->m_pParent;
			}
			else
			{
				if (!pSibling->m_pRight || pSibling->m_pRight->m_Color == LColor::BLACK)
				{
					if (pSibling->m_pLeft)
						pSibling->m_pLeft->m_Color = LColor::BLACK;

					pSibling->m_Color = LColor::RED;
					InternalRotateRight(pSibling);
					pSibling = pParent->m_pRight;
				}

				if (pSibling)
				{
					pSibling->m_Color = pParent->m_Color;
					pParent->m_Color = LColor::BLACK;

					if (pSibling->m_pRight)
					 pSibling->m_pRight->m_Color = LColor::BLACK;

					InternalRotateLeft(pParent);
				}

				pNode = m_pRoot;
			}
		}
		else
		{
			LNode* pSibling = pParent->m_pLeft;
			if (pSibling && pSibling->m_Color == LColor::RED)
			{
				pSibling->m_Color = LColor::BLACK;
				pParent->m_Color = LColor::RED;
				InternalRotateRight(pParent);
				pSibling = pParent->m_pLeft;
			}

			if (!pSibling)
				break;

			if ((!pSibling->m_pRight || pSibling->m_pRight->m_Color == LColor::BLACK) && (!pSibling->m_pLeft || pSibling->m_pLeft->m_Color == LColor::BLACK))
			{
				pSibling->m_Color = LColor::RED;
				pNode = pParent;
				pParent = pNode->m_pParent;
			}
			else
			{
				if (!pSibling->m_pLeft || pSibling->m_pLeft->m_Color == LColor::BLACK)
				{
					if (pSibling->m_pRight)
						pSibling->m_pRight->m_Color = LColor::BLACK;

					pSibling->m_Color = LColor::RED;
					InternalRotateLeft(pSibling);
					pSibling = pParent->m_pLeft;
				}

				if (pSibling)
				{
					pSibling->m_Color = pParent->m_Color;
					pParent->m_Color = LColor::BLACK;

					if (pSibling->m_pLeft)
						pSibling->m_pLeft->m_Color = LColor::BLACK;

					InternalRotateRight(pParent);
				}

				pNode = m_pRoot;
			}
		}
	}
	if (pNode)
		pNode->m_Color = LColor::BLACK;
}

// ----------------------------------------------------------------
// Function:	InternalTransplant
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalTransplant(LNode* pOld, LNode* pNew)
{
	if (!pOld->m_pParent)
		m_pRoot = pNew;
	else if (pOld == pOld->m_pParent->m_pLeft)
		pOld->m_pParent->m_pLeft = pNew;
	else
		pOld->m_pParent->m_pRight = pNew;

	if (pNew)
		pNew->m_pParent = pOld->m_pParent;
}

// ----------------------------------------------------------------
// Function:	InternalFindNode
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LNode* FTreeMap<TKey, TValue>::InternalFindNode(const TKey& Key) const
{
	LNode* pCurrent = m_pRoot;

	while (pCurrent)
	{
		if (Key < pCurrent->m_Key)
			pCurrent = pCurrent->m_pLeft;
		else if (pCurrent->m_Key < Key)
			pCurrent = pCurrent->m_pRight;
		else
			return pCurrent;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	InternalFindMin
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LNode* FTreeMap<TKey, TValue>::InternalFindMin(LNode* pNode)
{
	if (!pNode)
		return nullptr;

	while (pNode->m_pLeft)
		pNode = pNode->m_pLeft;

	return pNode;
}

// ----------------------------------------------------------------
// Function:	InternalFindMax
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LNode* FTreeMap<TKey, TValue>::InternalFindMax(LNode* pNode)
{
	if (!pNode)
		return nullptr;

	while (pNode->m_pRight)
		pNode = pNode->m_pRight;

	return pNode;
}

// ----------------------------------------------------------------
// Function:	InternalFindSuccessor
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LNode* FTreeMap<TKey, TValue>::InternalFindSuccessor(LNode* pNode)
{
	if (!pNode)
		return nullptr;

	if (pNode->m_pRight)
		return InternalFindMin(pNode->m_pRight);

	LNode* pParent = pNode->m_pParent;
	while (pParent && pNode == pParent->m_pRight)
	{
		pNode = pParent;
		pParent = pParent->m_pParent;
	}

	return pParent;
}

// ----------------------------------------------------------------
// Function:	InternalClearRecursive
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FTreeMap<TKey, TValue>::InternalClearRecursive(LNode* pNode)
{
	if (!pNode)
		return;

	InternalClearRecursive(pNode->m_pLeft);
	InternalClearRecursive(pNode->m_pRight);

	delete pNode;
}

// ----------------------------------------------------------------
// Function:	InternalCopyRecursive
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FTreeMap<TKey, TValue>::LNode* FTreeMap<TKey, TValue>::InternalCopyRecursive(const LNode* pNode, LNode* pParent)
{
	if (!pNode)
		return nullptr;

	LNode* pNew = new LNode(pNode->m_Key, pNode->m_Value);
	pNew->m_Color = pNode->m_Color;
	pNew->m_pParent = pParent;
	pNew->m_pLeft = InternalCopyRecursive(pNode->m_pLeft, pNew);
	pNew->m_pRight = InternalCopyRecursive(pNode->m_pRight, pNew);

	return pNew;
}
