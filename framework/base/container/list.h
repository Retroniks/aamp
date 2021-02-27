// ----------------------------------------------------------------
// File: list.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Function:	FList
// Description: This is some old shit, I wouldn't recommend using it
// ----------------------------------------------------------------
template <typename T>
class FList
{
	class LNode
	{
	public:
		// ----------------------------------------------------------------
		// Function:	LNode
		// Description: N/A
		// ----------------------------------------------------------------
		LNode(LNode* pPrevNode, LNode* pNextNode) : m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
		{
			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = this;

			if (m_pNextNode)
				m_pNextNode->m_pPrevNode = this;
		}

		// ----------------------------------------------------------------
		// Function:	LNode
		// Description: N/A
		// ----------------------------------------------------------------
		LNode(const T& Item, LNode* pPrevNode, LNode* pNextNode) : m_Item(Item), m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
		{
			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = this;

			if (m_pNextNode)
				m_pNextNode->m_pPrevNode = this;
		}

		// ----------------------------------------------------------------
		// Function:	~LNode
		// Description: N/A
		// ----------------------------------------------------------------
		~LNode()
		{
			if (m_pPrevNode)
				m_pPrevNode->m_pNextNode = m_pNextNode;

			if (m_pNextNode)
				m_pNextNode->m_pPrevNode = m_pPrevNode;
		}

		T			m_Item;
		LNode*		m_pPrevNode;
		LNode*		m_pNextNode;
	};

	//
	// LIterator
	//
	class LIterator
	{
		friend class FList;

	public:
		// ----------------------------------------------------------------
		// Function:	LIterator
		// Description: N/A
		// ----------------------------------------------------------------
		LIterator() : m_pCurrentNode(nullptr)
		{
		}

		// ----------------------------------------------------------------
		// Function:	LIterator
		// Description: N/A
		// ----------------------------------------------------------------
		LIterator(LNode* pNode) : m_pCurrentNode(pNode)
		{
		}

		// ----------------------------------------------------------------
		// Function:	~LIterator
		// Description: N/A
		// ----------------------------------------------------------------
		~LIterator()
		{
		}

		// ----------------------------------------------------------------
		// Function:	operator =
		// Description: Assign
		// ----------------------------------------------------------------
		void operator =(const LIterator& Iterator)
		{
			m_pCurrentNode = Iterator.m_pCurrentNode;
		}

		// ----------------------------------------------------------------
		// Function:	operator ==
		// Description: Compare
		// ----------------------------------------------------------------
		bool operator ==(const LIterator& Iterator) const
		{
			return m_pCurrentNode == Iterator.m_pCurrentNode;
		}

		// ----------------------------------------------------------------
		// Function:	operator ++
		// Description: Prefix version
		// ----------------------------------------------------------------
		LIterator& operator ++()
		{
			m_pCurrentNode = m_pCurrentNode->m_pNextNode;

			return *this;
		}

		// ----------------------------------------------------------------
		// Function:	operator --
		// Description: Prefix version
		// ----------------------------------------------------------------
		LIterator& operator --()
		{
			m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

			return *this;
		}

		// ----------------------------------------------------------------
		// Function:	operator ++
		// Description: Postfix version
		// ----------------------------------------------------------------
		LIterator operator ++(int)
		{
			LIterator Temp = *this;

			m_pCurrentNode = m_pCurrentNode->m_pNextNode;

			return Temp;
		}

		// ----------------------------------------------------------------
		// Function:	operator --
		// Description: Postfix version
		// ----------------------------------------------------------------
		LIterator operator --(int)
		{
			LIterator Temp = *this;

			m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

			return Temp;
		}

		// ----------------------------------------------------------------
		// Function:	operator +
		// Description: N/A
		// ----------------------------------------------------------------
		LIterator operator +(int _N)
		{
			if (_N < 0)
				return operator -(_N);

			LNode* pNode = m_pCurrentNode;

			while (_N-- > 0)
			{
				pNode = pNode->m_pNextNode;

				if (!pNode)
					return Iterator(nullptr);
			}

			return Iterator(pNode);
		}

		// ----------------------------------------------------------------
		// Function:	operator -
		// Description: N/A
		// ----------------------------------------------------------------
		LIterator operator -(int n)
		{
			if (n < 0)
				return operator +(n);

			LNode* pNode = m_pCurrentNode;

			while (n-- > 0)
			{
				pNode = pNode->m_pPrevNode;

				if (!pNode)
					return Iterator(nullptr);
			}

			return Iterator(pNode);
		}

		// ----------------------------------------------------------------
		// Function:	operator ->
		// Description: N/A
		// ----------------------------------------------------------------
		T* operator ->()
		{
			return &m_pCurrentNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Function:	operator *
		// Description: N/A
		// ----------------------------------------------------------------
		T& operator *()
		{
			return m_pCurrentNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Function:	operator !=
		// Description: N/A
		// ----------------------------------------------------------------
		bool operator !=(const void* pPtr)
		{
			return m_pCurrentNode != (LNode*)pPtr;
		}

		// ----------------------------------------------------------------
		// Function:	operator !=
		// Description: N/A
		// ----------------------------------------------------------------
		bool operator !=(const LIterator& Iterator)
		{
			return m_pCurrentNode != Iterator.m_pCurrentNode;
		}

	private:
		LNode*		m_pCurrentNode;
	};

public:
	typedef LIterator Iterator;

	// ----------------------------------------------------------------
	// Function:	FList
	// Description: N/A
	// ----------------------------------------------------------------
	FList()
	{
		m_pFirstNode	= new LNode(0,0);
		m_pLastNode		= m_pFirstNode;
		m_ItemCount		= 0;
	}

	// ----------------------------------------------------------------
	// Function:	FList
	// Description: N/A
	// ----------------------------------------------------------------
	FList(const Iterator& Iterator)
	{
		m_pFirstNode	= new LNode(-1,0,0);
		m_pLastNode		= m_pFirstNode;
		m_ItemCount		= 0;

		for (LIterator Iter = Iterator; Iter.m_pCurrentNode->m_pNextNode; Iter++)
			PushBack(*Iter);
	}

	// ----------------------------------------------------------------
	// Function:	FList
	// Description: N/A
	// ----------------------------------------------------------------
	FList(const FList<T> &List)
	{
		m_pFirstNode	= new LNode(-1,0,0);
		m_pLastNode		= m_pFirstNode;
		m_ItemCount		= 0;

		for (Iterator Iter = List.Begin(); Iter != List.End(); Iter++)
			PushBack(*Iter);
	}

	// ----------------------------------------------------------------
	// Function:	~FList
	// Description: N/A
	// ----------------------------------------------------------------
	virtual ~FList()
	{
		Clear();

		// Release the traling node
		delete m_pFirstNode;
	}

	// ----------------------------------------------------------------
	// Function:	Insert
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator Insert(const Iterator& Iterator, const T& Item)
	{
		LNode* pNode = new LNode(Item, Iterator.m_pCurrentNode->m_pPrevNode, Iterator.m_pCurrentNode);

		if (Iterator.m_pCurrentNode == m_pFirstNode)
			m_pFirstNode = Iterator.m_pCurrentNode->m_pPrevNode;

		m_ItemCount++;

		return pNode;
	}

	// ----------------------------------------------------------------
	// Function:	InsertFirst
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator InsertFirst(const T& Item)
	{
		return Insert(GetBegin(), Item);
	}

	// ----------------------------------------------------------------
	// Function:	PushBack
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator PushBack(const T& Item)
	{
		return Insert(GetEnd(), Item);
	}

	// ----------------------------------------------------------------
	// Function:	Remove
	// Description: N/A
	// ----------------------------------------------------------------
	bool Remove(const Iterator& Iterator)
	{
		if (Iterator == GetEnd())
			return false;

		if (Iterator.m_pCurrentNode == m_pFirstNode)
			m_pFirstNode = Iterator.m_pCurrentNode->m_pNextNode;

		delete Iterator.m_pCurrentNode;

		m_ItemCount--;

		return true;
	}

	// ----------------------------------------------------------------
	// Function:	RemoveFirst
	// Description: N/A
	// ----------------------------------------------------------------
	bool RemoveFirst()
	{
		return Remove(GetBegin());
	}

	// ----------------------------------------------------------------
	// Function:	PopBack
	// Description: N/A
	// ----------------------------------------------------------------
	bool PopBack()
	{
		return Remove(--GetEnd());
	}

	// ----------------------------------------------------------------
	// Function:	Clear
	// Description: Release memory for all nodes
	//				except the trailing node
	// ----------------------------------------------------------------
	void Clear()
	{
		LNode* pNode = m_pFirstNode;

		while (pNode && pNode->m_pNextNode)
		{
			pNode = pNode->m_pNextNode;

			delete m_pFirstNode;

			m_pFirstNode = pNode;
		}

		m_ItemCount = 0;
	}

	// ----------------------------------------------------------------
	// Function:	GetFirst
	// Description: Returns the first element
	// ----------------------------------------------------------------
	T GetFirst() const
	{
		return m_pFirstNode->m_Item;
	}

	// ----------------------------------------------------------------
	// Function:	GetLast
	// Description: Returns the last element
	// ----------------------------------------------------------------
	T GetLast()
	{
		return m_pLastNode->m_pPrevNode->m_Item;
	}

	// ----------------------------------------------------------------
	// Function:	GetBegin
	// Description: Returns an iterator to the last element
	// ----------------------------------------------------------------
	LIterator GetBegin()
	{
		return Iterator(m_pFirstNode);
	}

	// ----------------------------------------------------------------
	// Function:	GetEnd
	// Description: Returns an iterator to the first element
	// ----------------------------------------------------------------
	LIterator GetEnd()
	{
		return Iterator(m_pLastNode);
	}

	// ----------------------------------------------------------------
	// Function:	IsEmpty
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsEmpty() const
	{
		return m_ItemCount == 0;
	}

	// ----------------------------------------------------------------
	// Function:	GetLength
	// Description: N/A
	// ----------------------------------------------------------------
	int GetLength() const
	{
		return m_ItemCount;
	}

	// ----------------------------------------------------------------
	// Function:	Sort
	// Description: N/A
	// ----------------------------------------------------------------
	void Sort(bool (*pfnCmp)(T, T))
	{
		for (Iterator i = GetBegin(); i != GetEnd() - 1;)
		{
			if (pfnCmp(*(i + 1), *i))
			{
				T Temp = *i;
				*i = *(i + 1);
				*(i + 1) = Temp;

				i = GetBegin();
			}
			else
				i++;
		}
	}

private:
	void operator =(const FList<T> &) { }

	LNode*		m_pFirstNode;
	LNode*		m_pLastNode;
	int			m_ItemCount;
};
