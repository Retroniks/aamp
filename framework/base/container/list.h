// ----------------------------------------------------------------
// File: list.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/memory/memory.h>

// ----------------------------------------------------------------
// Function:	FList
// Description:	Linked list
//				This was one of the first classes ever written in the framework,
// 				around 2000-2001. It has since then been neglected and not used
//				but it was updated on 2025-12-22 to be usable
// ----------------------------------------------------------------
template <typename T>
class FList
{
	// ----------------------------------------------------------------
	// Class:		LNode
	// Description:	N/A
	// ----------------------------------------------------------------
	class LNode
	{
	public:
		// Construct trailing node
		LNode() : m_pPrevNode(nullptr), m_pNextNode(nullptr)
		{
			FMemory::Fill(m_aValueStorage, sizeof(T), 0xFE);
		}

		// Construct node with value and link prev/next nodes
		LNode(LNode* pPrevNode, LNode* pNextNode, const T& Value) : m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
		{
			F_ASSERT(pNextNode != nullptr);
			m_pNextNode->m_pPrevNode = this;

			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = this;

			FCopyConstruct(GetValue(), Value);
		}

		// Construct node with value using move and link prev/next nodes
		LNode(LNode* pPrevNode, LNode* pNextNode, T&& Value) noexcept : m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
		{
			F_ASSERT(pNextNode != nullptr);
			m_pNextNode->m_pPrevNode = this;

			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = this;

			FMoveConstruct(GetValue(), Value);
		}

		// Destruct node and relink prev/next nodes
		~LNode()
		{
			if (IsTrailing() == false)
				FDestruct(GetValue());

			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = m_pNextNode;
			if (m_pNextNode)
				m_pNextNode->m_pPrevNode = m_pPrevNode;
		}

		// Returns pointer to previous node
		F_INLINE LNode* GetPrevNode() const { return m_pPrevNode; }
		// Returns pointer to next node
		F_INLINE LNode* GetNextNode() const { return m_pNextNode; }
		// Returns reference to value
		F_INLINE T& GetValue() { F_ASSERT(IsTrailing() == false); return reinterpret_cast<T&>(m_aValueStorage); }
		// Returns const reference to value
		F_INLINE const T& GetValue() const { F_ASSERT(IsTrailing() == false); return reinterpret_cast<const T&>(m_aValueStorage); }
		// Returns true if this is the trailing node
		F_INLINE bool IsTrailing() const { return m_pNextNode == nullptr; }

	private:
		LNode* m_pPrevNode;
		LNode* m_pNextNode;
		alignas(T) uint8 m_aValueStorage[sizeof(T)];
	};

	// ----------------------------------------------------------------
	// Class:		LIterator
	// Description:	N/A
	// ----------------------------------------------------------------
	class LIterator
	{
		friend class FList;

	public:
		// Empty constructor
		F_INLINE LIterator() : m_pCurrentNode(nullptr) { }
		// Constructor with node pointer
		F_INLINE LIterator(LNode* pNode) : m_pCurrentNode(pNode) { }
		// Default destructor
		F_INLINE ~LIterator() = default;

		// Returns true if iterator is valid
		F_INLINE bool IsValid() const { return m_pCurrentNode != nullptr; }
		// Assignment operator
		F_INLINE void operator = (const LIterator& It) { m_pCurrentNode = It.m_pCurrentNode; }
		// Equality operator
		F_INLINE bool operator == (const LIterator& It) const { return m_pCurrentNode == It.m_pCurrentNode; }
		// Inequality operator
		F_INLINE bool operator != (const LIterator& It) const { return m_pCurrentNode != It.m_pCurrentNode; }
		// Arrow operator
		F_INLINE T* operator -> () { F_ASSERT(IsValid()); return &m_pCurrentNode->GetValue(); }
		// Dereference operator
		F_INLINE T& operator * () { F_ASSERT(IsValid()); return m_pCurrentNode->GetValue(); }

		// Prefix increment
		LIterator& operator ++ ()
		{
			if (m_pCurrentNode)
				m_pCurrentNode = m_pCurrentNode->GetNextNode();

			return *this;
		}

		// Prefix decrement
		LIterator& operator -- ()
		{
			if (m_pCurrentNode)
				m_pCurrentNode = m_pCurrentNode->GetPrevNode();

			return *this;
		}

		// Postfix increment
		LIterator operator ++ (int)
		{
			LIterator Temp = *this;

			if (m_pCurrentNode)
				m_pCurrentNode = m_pCurrentNode->GetNextNode();

			return Temp;
		}

		// Postfix decrement
		LIterator operator -- (int)
		{
			LIterator Temp = *this;

			if (m_pCurrentNode)
				m_pCurrentNode = m_pCurrentNode->GetPrevNode();

			return Temp;
		}

	private:
		LNode* m_pCurrentNode;
	};

public:
	// Construct empty linked list
	FList();
	// Construct a copy starting from iterator and copying all elements until end
	explicit FList(const LIterator& It);
	// Construct a copy
	FList(const FList<T>& List);
	// Construct from rvalue reference
	FList(FList<T>&& rList);
	// Destructs the linked list
	~FList();

	// Clear list
	void Clear();
	// Insert value before the specified iterator position
	LIterator Insert(const LIterator& It, const T& Value);
	// Insert value before the specified iterator position using move semantics
	LIterator Insert(const LIterator& It, T&& Value);
	// Insert value at the beginning of the list
	LIterator PushFront(const T& Value) { return Insert(GetBegin(), Value); }
	// Insert value at the beginning of the list using move semantics
	LIterator PushFront(T&& Value) { return Insert(GetBegin(), FMove(Value)); }
	// Insert value at the end of the list
	LIterator PushBack(const T& Value) { return Insert(GetEnd(), Value); }
	// Insert value at the end of the list using move semantics
	LIterator PushBack(T&& Value) { return Insert(GetEnd(), FMove(Value)); }
	// Remove the last element
	bool PopBack() { return Remove(--GetEnd()); }
	// Remove the element at the specified iterator position
	bool Remove(const LIterator& It);
	// Remove the first element
	bool RemoveFirst() { return Remove(GetBegin()); }

	// Sort list using default < operator
	void Sort();
	// Sort list with custom comparison function
	void Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext = nullptr);

	// Returns the first element
	const T& GetFirst() const { F_ASSERT(m_nSize > 0); return m_pFirstNode->GetValue(); }
	// Returns the last element
	const T& GetLast() const { F_ASSERT(m_nSize > 0); return m_pLastNode->GetPrevNode()->GetValue(); }
	// Returns an iterator to the first element
	LIterator GetBegin() const { return LIterator(m_pFirstNode); }
	// Returns an iterator to one past the last element
	LIterator GetEnd() const { return LIterator(m_pLastNode); }
	// Returns the number of elements in the list
	int GetLength() const { return m_nSize; }
	// Returns true if the list is empty
	bool IsEmpty() const { return m_nSize == 0; }

	// Equality operator
	bool operator == (const FList<T>& Other) const;
	// Inequality operator
	bool operator != (const FList<T>& Other) const { return !(*this == Other); }
	// Copy assignment operator
	FList<T>& operator = (const FList<T>& Other);
	// Move assignment operator
	FList<T>& operator = (FList<T>&& rOther) noexcept;

	// Standard begin/end iterators
	F_INLINE LIterator begin() noexcept { return GetBegin(); }
	F_INLINE LIterator end() noexcept { return GetEnd(); }
	F_INLINE const LIterator begin() const noexcept { return GetBegin(); }
	F_INLINE const LIterator end() const noexcept { return GetEnd(); }

private:
	LNode* m_pFirstNode;
	LNode* m_pLastNode;
	int m_nSize;
};

// ----------------------------------------------------------------
// Function:	FList
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::FList()
{
	m_pFirstNode = m_pLastNode = new LNode;
	m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	FList
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::FList(const LIterator& It)
{
	m_pFirstNode = m_pLastNode = new LNode;
	m_nSize = 0;

	for (auto It2 = It; It2 != GetEnd(); It2++)
		PushBack(*It2);
}

// ----------------------------------------------------------------
// Function:	FList
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::FList(const FList<T>& List)
{
	m_pFirstNode = m_pLastNode = new LNode;
	m_nSize = 0;

	for (auto It = List.GetBegin(); It != List.GetEnd(); It++)
		PushBack(*It);
}

// ----------------------------------------------------------------
// Function:	FList
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::FList(FList<T>&& rList)
{
	m_pFirstNode = rList.m_pFirstNode;
	m_pLastNode = rList.m_pLastNode;
	m_nSize = rList.m_nSize;

	rList.m_pFirstNode = rList.m_pLastNode = new LNode;
	rList.m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	~FList
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::~FList()
{
	Clear();

	// Delete traling node
	delete m_pFirstNode;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FList<T>::Clear()
{
	LNode* pNode = m_pFirstNode;

	while (pNode && pNode->GetNextNode())
	{
		LNode* pNextNode = pNode->GetNextNode();
		delete pNode;
		pNode = pNextNode;
	}

	m_pFirstNode = m_pLastNode;
	m_nSize = 0;
}

// ----------------------------------------------------------------
// Function:	Insert
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::LIterator FList<T>::Insert(const LIterator& It, const T& Value)
{
	F_ASSERT(It.IsValid());

	LNode* pPrevNode = It.m_pCurrentNode->GetPrevNode();
	LNode* pNextNode = It.m_pCurrentNode;
	LNode* pNode = new LNode(pPrevNode, pNextNode, Value);

	if (It.m_pCurrentNode == m_pFirstNode)
		m_pFirstNode = It.m_pCurrentNode->GetPrevNode();

	m_nSize++;

	return pNode;
}

// ----------------------------------------------------------------
// Function:	Insert
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>::LIterator FList<T>::Insert(const LIterator& It, T&& Value)
{
	F_ASSERT(It.IsValid());

	LNode* pPrevNode = It.m_pCurrentNode->GetPrevNode();
	LNode* pNextNode = It.m_pCurrentNode;
	LNode* pNode = new LNode(pPrevNode, pNextNode, FMove(Value));

	if (It.m_pCurrentNode == m_pFirstNode)
		m_pFirstNode = It.m_pCurrentNode->GetPrevNode();

	m_nSize++;

	return pNode;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FList<T>::Remove(const LIterator& It)
{
	if (!It.IsValid() || It == GetEnd())
		return false;

	if (It.m_pCurrentNode == m_pFirstNode)
		m_pFirstNode = It.m_pCurrentNode->GetNextNode();

	delete It.m_pCurrentNode;

	m_nSize--;

	return true;
}

// ----------------------------------------------------------------
// Function:	Sort
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FList<T>::Sort()
{
	if (m_nSize <= 1)
		return;

	// Simple bubble sort for linked list
	bool bSwapped = true;
	while (bSwapped)
	{
		bSwapped = false;
		auto It1 = GetBegin();
		auto It2 = GetBegin();
		++It2;

		while (It2 != GetEnd())
		{
			if (*It2 < *It1)
			{
				// Swap values
				T Temp = *It1;
				*It1 = *It2;
				*It2 = Temp;
				bSwapped = true;
			}

			++It1;
			++It2;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Sort
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FList<T>::Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext)
{
	if (m_nSize <= 1)
		return;

	// Simple bubble sort for linked list with custom comparison
	bool bSwapped = true;
	while (bSwapped)
	{
		bSwapped = false;
		auto It1 = GetBegin();
		auto It2 = GetBegin();
		++It2;

		while (It2 != GetEnd())
		{
			if (pfnCompare(*It2, *It1, pContext))
			{
				// Swap values
				T Temp = *It1;
				*It1 = *It2;
				*It2 = Temp;
				bSwapped = true;
			}

			++It1;
			++It2;
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FList<T>::operator == (const FList<T>& Other) const
{
	if (m_nSize != Other.m_nSize)
		return false;

	auto It1 = GetBegin();
	auto It2 = Other.GetBegin();

	while (It1 != GetEnd())
	{
		if (!(*It1 == *It2))
			return false;

		++It1;
		++It2;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>& FList<T>::operator = (const FList<T>& Other)
{
	if (this != &Other)
	{
		Clear();

		for (auto It = Other.GetBegin(); It != Other.GetEnd(); ++It)
			PushBack(*It);
	}

	return *this;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FList<T>& FList<T>::operator = (FList<T>&& rOther) noexcept
{
	if (this != &rOther)
	{
		Clear();
		delete m_pFirstNode;

		m_pFirstNode = rOther.m_pFirstNode;
		m_pLastNode = rOther.m_pLastNode;
		m_nSize = rOther.m_nSize;

		rOther.m_pFirstNode = rOther.m_pLastNode = new LNode;
		rOther.m_nSize = 0;
	}

	return *this;
}
