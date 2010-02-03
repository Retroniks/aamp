// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: list.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_LIST
#define FRAMEWORK_LIST

namespace NFramework
{

	//
	// Linked List
	//
	template <typename T>
	class TList
	{
		//
		// Node
		//
		class CNode
		{
		public:
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	CNode
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CNode(CNode *pPrevNode, CNode *pNextNode) : m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
			{
				if (m_pPrevNode)
					m_pPrevNode->m_pNextNode = this;

				if (m_pNextNode)
					m_pNextNode->m_pPrevNode = this;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	CNode
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CNode(const T &Item, CNode *pPrevNode, CNode *pNextNode) : m_Item(Item), m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
			{
				if (m_pPrevNode)
					m_pPrevNode->m_pNextNode = this;

				if (m_pNextNode)
					m_pNextNode->m_pPrevNode = this;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	~CNode
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			~CNode()
			{
				if (m_pPrevNode)
					m_pPrevNode->m_pNextNode = m_pNextNode;

				if (m_pNextNode)
					m_pNextNode->m_pPrevNode = m_pPrevNode;
			}

			T			m_Item;
			CNode*		m_pPrevNode;
			CNode*		m_pNextNode;
		};

		//
		// CIterator
		//
		class CIterator
		{
			friend class TList;

		public:
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	CIterator
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator() : m_pCurrentNode(0x0)
			{
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	CIterator
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator(CNode *pNode) : m_pCurrentNode(pNode)
			{
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	~CIterator
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			~CIterator()
			{
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator =
			// Description: Assign
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			void operator =(const CIterator &Iterator)
			{
				m_pCurrentNode = Iterator.m_pCurrentNode;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator ==
			// Description: Compare
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			bool operator ==(const CIterator &Iterator) const
			{
				return m_pCurrentNode == Iterator.m_pCurrentNode;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator ++
			// Description: Prefix version
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator& operator ++()
			{
				m_pCurrentNode = m_pCurrentNode->m_pNextNode;

				return *this;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator --
			// Description: Prefix version
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator& operator --()
			{
				m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

				return *this;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator ++
			// Description: Postfix version
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator operator ++(int)
			{
				CIterator Temp = *this;

				m_pCurrentNode = m_pCurrentNode->m_pNextNode;

				return Temp;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator --
			// Description: Postfix version
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator operator --(int)
			{
				CIterator Temp = *this;

				m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

				return Temp;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator +
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator operator +(int _N)
			{
				if (_N < 0)
					return operator -(_N);

				CNode *pNode = m_pCurrentNode;

				while (_N-- > 0)
				{
					pNode = pNode->m_pNextNode;

					if (!pNode)
						return Iterator(0x0);
				}

				return Iterator(pNode);
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator -
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			CIterator operator -(int n)
			{
				if (n < 0)
					return operator +(n);

				CNode *pNode = m_pCurrentNode;

				while (n-- > 0)
				{
					pNode = pNode->m_pPrevNode;

					if (!pNode)
						return Iterator(0x0);
				}

				return Iterator(pNode);
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator ->
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			T* operator ->()
			{
				return &m_pCurrentNode->m_Item;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator *
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			T& operator *()
			{
				return m_pCurrentNode->m_Item;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator !=
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			bool operator !=(const void *pPtr)
			{
				return m_pCurrentNode != (CNode *)pPtr;
			}

			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			// Function:	operator !=
			// Description: N/A
			// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
			bool operator !=(const CIterator &Iterator)
			{
				return m_pCurrentNode != Iterator.m_pCurrentNode;
			}

		private:
			CNode*		m_pCurrentNode;
		};

	public:
		typedef CIterator Iterator;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TList
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TList()
		{
			m_pFirstNode	= FNew CNode(0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TList
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TList(const Iterator &Iterator)
		{
			m_pFirstNode	= FNew CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (CIterator Iter = Iterator; Iter.m_pCurrentNode->m_pNextNode; Iter++)
				PushBack(*Iter);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	TList
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TList(const TList<T> &List)
		{
			m_pFirstNode	= FNew CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (Iterator Iter = List.Begin(); Iter != List.End(); Iter++)
				PushBack(*Iter);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	~TList
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		virtual ~TList()
		{
			Clear();

			// Release the traling node
			delete m_pFirstNode;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Insert
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator Insert(const Iterator &Iterator, const T &Item)
		{
			CNode *pNode = FNew CNode(Item, Iterator.m_pCurrentNode->m_pPrevNode, Iterator.m_pCurrentNode);

			if (Iterator.m_pCurrentNode == m_pFirstNode)
				m_pFirstNode = Iterator.m_pCurrentNode->m_pPrevNode;

			m_ItemCount++;

			return pNode;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	InsertFirst
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator InsertFirst(const T &Item)
		{
			return Insert(GetBegin(), Item);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	PushBack
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator PushBack(const T &Item)
		{
			return Insert(GetEnd(), Item);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Remove
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool Remove(const Iterator &Iterator)
		{
			if (Iterator == GetEnd())
				return false;

			if (Iterator.m_pCurrentNode == m_pFirstNode)
				m_pFirstNode = Iterator.m_pCurrentNode->m_pNextNode;

			delete Iterator.m_pCurrentNode;

			m_ItemCount--;

			return true;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	RemoveFirst
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool RemoveFirst()
		{
			return Remove(GetBegin());
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	PopBack
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool PopBack()
		{
			return Remove(--GetEnd());
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Clear
		// Description: Release memory for all nodes
		//				except the trailing node
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void Clear()
		{
			CNode *pNode = m_pFirstNode;

			while (pNode && pNode->m_pNextNode)
			{
				pNode = pNode->m_pNextNode;

				delete m_pFirstNode;

				m_pFirstNode = pNode;
			}
			
			m_ItemCount = 0;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetFirst
		// Description: Returns the first element
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		T GetFirst() const
		{
			return m_pFirstNode->m_Item;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetLast
		// Description: Returns the last element
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		T GetLast()
		{
			return m_pLastNode->m_pPrevNode->m_Item;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetBegin
		// Description: Returns an iterator to the last element
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator GetBegin()
		{
			return Iterator(m_pFirstNode);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetEnd
		// Description: Returns an iterator to the first element
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator GetEnd()
		{
			return Iterator(m_pLastNode);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	IsEmpty
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool IsEmpty() const
		{
			return m_ItemCount == 0;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetLength
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		int GetLength() const
		{
			return m_ItemCount;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Sort
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
		void operator =(const TList<T> &) { }

		CNode*		m_pFirstNode;
		CNode*		m_pLastNode;
		int			m_ItemCount;
	};

}

#endif
