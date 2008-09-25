// ----------------------------------------------------------------
// File: list.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CNode(CNode *pPrevNode, CNode *pNextNode) : m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
			{
				if (m_pPrevNode)
					m_pPrevNode->m_pNextNode = this;

				if (m_pNextNode)
					m_pNextNode->m_pPrevNode = this;
			}

			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CNode(const T &Item, CNode *pPrevNode, CNode *pNextNode) : m_Item(Item), m_pPrevNode(pPrevNode), m_pNextNode(pNextNode)
			{
				if (m_pPrevNode)
					m_pPrevNode->m_pNextNode = this;

				if (m_pNextNode)
					m_pNextNode->m_pPrevNode = this;
			}

			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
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
			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CIterator() : m_pCurrentNode(0x0)
			{
			}

			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CIterator(CNode *pNode) : m_pCurrentNode(pNode)
			{
			}

			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			~CIterator()
			{
			}

			// ----------------------------------------------------------------
			// Name:		operator =
			// Description: Assign
			// ----------------------------------------------------------------
			void operator =(const CIterator &Iterator)
			{
				m_pCurrentNode = Iterator.m_pCurrentNode;
			}

			// ----------------------------------------------------------------
			// Name:		operator ==
			// Description: Compare
			// ----------------------------------------------------------------
			bool operator ==(const CIterator &Iterator) const
			{
				return m_pCurrentNode == Iterator.m_pCurrentNode;
			}

			// ----------------------------------------------------------------
			// Name:		operator ++
			// Description: Prefix version
			// ----------------------------------------------------------------
			CIterator& operator ++()
			{
				m_pCurrentNode = m_pCurrentNode->m_pNextNode;

				return *this;
			}

			// ----------------------------------------------------------------
			// Name:		operator --
			// Description: Prefix version
			// ----------------------------------------------------------------
			CIterator& operator --()
			{
				m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

				return *this;
			}

			// ----------------------------------------------------------------
			// Name:		operator ++
			// Description: Postfix version
			// ----------------------------------------------------------------
			CIterator operator ++(int)
			{
				CIterator Temp = *this;

				m_pCurrentNode = m_pCurrentNode->m_pNextNode;

				return Temp;
			}

			// ----------------------------------------------------------------
			// Name:		operator --
			// Description: Postfix version
			// ----------------------------------------------------------------
			CIterator operator --(int)
			{
				CIterator Temp = *this;

				m_pCurrentNode = m_pCurrentNode->m_pPrevNode;

				return Temp;
			}

			// ----------------------------------------------------------------
			// Name:		operator +
			// Description: None
			// ----------------------------------------------------------------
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

			// ----------------------------------------------------------------
			// Name:		operator -
			// Description: None
			// ----------------------------------------------------------------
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

			// ----------------------------------------------------------------
			// Name:		operator ->
			// Description: None
			// ----------------------------------------------------------------
			T* operator ->()
			{
				return &m_pCurrentNode->m_Item;
			}

			// ----------------------------------------------------------------
			// Name:		operator *
			// Description: None
			// ----------------------------------------------------------------
			T& operator *()
			{
				return m_pCurrentNode->m_Item;
			}

			// ----------------------------------------------------------------
			// Name:		operator !=
			// Description: None
			// ----------------------------------------------------------------
			bool operator !=(const void *pPtr)
			{
				return m_pCurrentNode != (CNode *)pPtr;
			}

			// ----------------------------------------------------------------
			// Name:		operator !=
			// Description: None
			// ----------------------------------------------------------------
			bool operator !=(const CIterator &Iterator)
			{
				return m_pCurrentNode != Iterator.m_pCurrentNode;
			}

		private:
			CNode*		m_pCurrentNode;
		};

	public:
		typedef CIterator Iterator;

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TList()
		{
			m_pFirstNode	= new CNode(0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TList(const Iterator &Iterator)
		{
			m_pFirstNode	= new CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (CIterator Iter = Iterator; Iter.m_pCurrentNode->m_pNextNode; Iter++)
				InsertLast(*Iter);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TList(const TList<T> &List)
		{
			m_pFirstNode	= new CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (Iterator Iter = List.Begin(); Iter != List.End(); Iter++)
				InsertLast(*Iter);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		virtual ~TList()
		{
			Clear();

			// Release the traling node
			delete m_pFirstNode;
		}

		// ----------------------------------------------------------------
		// Name:		Insert
		// Description: None
		// ----------------------------------------------------------------
		CIterator Insert(const Iterator &Iterator, const T &Item)
		{
			CNode *pNode = new CNode(Item, Iterator.m_pCurrentNode->m_pPrevNode, Iterator.m_pCurrentNode);

			if (Iterator.m_pCurrentNode == m_pFirstNode)
				m_pFirstNode = Iterator.m_pCurrentNode->m_pPrevNode;

			m_ItemCount++;

			return pNode;
		}

		// ----------------------------------------------------------------
		// Name:		InsertFirst
		// Description: None
		// ----------------------------------------------------------------
		CIterator InsertFirst(const T &Item)
		{
			return Insert(GetBegin(), Item);
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		CIterator InsertLast(const T &Item)
		{
			return Insert(GetEnd(), Item);
		}

		// ----------------------------------------------------------------
		// Name:		Remove
		// Description: None
		// ----------------------------------------------------------------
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

		// ----------------------------------------------------------------
		// Name:		RemoveFirst
		// Description: None
		// ----------------------------------------------------------------
		bool RemoveFirst()
		{
			return Remove(GetBegin());
		}

		// ----------------------------------------------------------------
		// Name:		RemoveLast
		// Description: None
		// ----------------------------------------------------------------
		bool RemoveLast()
		{
			return Remove(--GetEnd());
		}

		// ----------------------------------------------------------------
		// Name:		Clear
		// Description: Release memory for all nodes
		//				except the trailing node
		// ----------------------------------------------------------------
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

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: Returns the first element
		// ----------------------------------------------------------------
		T GetFirst() const
		{
			return m_pFirstNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: Returns the last element
		// ----------------------------------------------------------------
		T GetLast()
		{
			return m_pLastNode->m_pPrevNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Name:		GetBegin
		// Description: Returns an iterator to the last element
		// ----------------------------------------------------------------
		CIterator GetBegin()
		{
			return Iterator(m_pFirstNode);
		}

		// ----------------------------------------------------------------
		// Name:		GetEnd
		// Description: Returns an iterator to the first element
		// ----------------------------------------------------------------
		CIterator GetEnd()
		{
			return Iterator(m_pLastNode);
		}

		// ----------------------------------------------------------------
		// Name:		IsEmpty
		// Description: None
		// ----------------------------------------------------------------
		bool IsEmpty() const
		{
			return m_ItemCount == 0;
		}

		// ----------------------------------------------------------------
		// Name:		GetLength
		// Description: None
		// ----------------------------------------------------------------
		int GetLength() const
		{
			return m_ItemCount;
		}

		// ----------------------------------------------------------------
		// Name:		Sort
		// Description: None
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
		void operator =(const TList<T> &) { }

		CNode*		m_pFirstNode;
		CNode*		m_pLastNode;
		int			m_ItemCount;
	};

}

#endif
