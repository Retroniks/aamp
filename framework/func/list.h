// ----------------------------------------------------------------
// File: list.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_LIST_
#define _FRAMEWORK_LIST_

namespace NFramework
{

	//
	// Linked List
	//
	template <typename T>
	class TList
	{
		//
		// CNode
		//
		class CNode
		{
		public:
			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CNode(CNode *_pPrevNode,CNode *_pNextNode) : m_pPrevNode(_pPrevNode), m_pNextNode(_pNextNode)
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
			CNode(const T &_Item,CNode *_pPrevNode,CNode *_pNextNode) : m_Item(_Item),m_pPrevNode(_pPrevNode),m_pNextNode(_pNextNode)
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
			CIterator() : m_pCurrentNode(NULL)
			{
			}

			// ----------------------------------------------------------------
			// Name:		None
			// Description: None
			// ----------------------------------------------------------------
			CIterator(CNode *_pNode) : m_pCurrentNode(_pNode)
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
			void operator =(const CIterator &_Iterator)
			{
				m_pCurrentNode = _Iterator.m_pCurrentNode;
			}

			// ----------------------------------------------------------------
			// Name:		operator ==
			// Description: Compare
			// ----------------------------------------------------------------
			bool operator ==(const CIterator &_Iterator) const
			{
				return m_pCurrentNode == _Iterator.m_pCurrentNode;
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
						return Iterator(NULL);
				}

				return Iterator(pNode);
			}

			// ----------------------------------------------------------------
			// Name:		operator -
			// Description: None
			// ----------------------------------------------------------------
			CIterator operator -(int _N)
			{
				if (_N < 0)
					return operator +(_N);

				CNode *pNode = m_pCurrentNode;

				while (_N-- > 0)
				{
					pNode = pNode->m_pPrevNode;

					if (!pNode)
						return Iterator(NULL);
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
			bool operator !=(const void *_pPtr)
			{
				return m_pCurrentNode != (CNode *)_pPtr;
			}

			// ----------------------------------------------------------------
			// Name:		operator !=
			// Description: None
			// ----------------------------------------------------------------
			bool operator !=(const CIterator &_Iterator)
			{
				return m_pCurrentNode != _Iterator.m_pCurrentNode;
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
		TList(const Iterator &_Iterator)
		{
			m_pFirstNode	= new CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (Iterator Iter = _Iterator; Iter.m_pCurrentNode->m_pNextNode; Iter++)
				InsertLast(*Iter);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TList(const TList<T> &_List)
		{
			m_pFirstNode	= new CNode(-1,0,0);
			m_pLastNode		= m_pFirstNode;
			m_ItemCount		= 0;

			for (Iterator Iter = _List.Begin(); Iter != _List.End(); Iter++)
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
		CIterator Insert(const Iterator &_Iterator,const T &_Item)
		{
			CNode *pNode = new CNode(_Item,_Iterator.m_pCurrentNode->m_pPrevNode,_Iterator.m_pCurrentNode);

			if (_Iterator.m_pCurrentNode == m_pFirstNode)
				m_pFirstNode = _Iterator.m_pCurrentNode->m_pPrevNode;

			m_ItemCount++;

			return pNode;
		}

		// ----------------------------------------------------------------
		// Name:		InsertFirst
		// Description: None
		// ----------------------------------------------------------------
		CIterator InsertFirst(const T &_Item)
		{
			return Insert(Begin(),_Item);
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		CIterator InsertLast(const T &_Item)
		{
			return Insert(End(),_Item);
		}

		// ----------------------------------------------------------------
		// Name:		Erase
		// Description: None
		// ----------------------------------------------------------------
		bool Erase(const Iterator &_Iterator)
		{
			if (_Iterator == End())
				return false;

			if (_Iterator.m_pCurrentNode == m_pFirstNode)
				m_pFirstNode = _Iterator.m_pCurrentNode->m_pNextNode;

			delete _Iterator.m_pCurrentNode;

			m_ItemCount--;

			return true;
		}

		// ----------------------------------------------------------------
		// Name:		EraseFirst
		// Description: None
		// ----------------------------------------------------------------
		bool EraseFirst()
		{
			return Erase(Begin());
		}

		// ----------------------------------------------------------------
		// Name:		EraseLast
		// Description: None
		// ----------------------------------------------------------------
		bool EraseLast()
		{
			return Erase(--End());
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
		// Name:		First
		// Description: Returns the first element
		// ----------------------------------------------------------------
		T First() const
		{
			return m_pFirstNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Name:		Last
		// Description: Returns the last element
		// ----------------------------------------------------------------
		T Last()
		{
			return m_pLastNode->m_pPrevNode->m_Item;
		}

		// ----------------------------------------------------------------
		// Name:		Begin
		// Description: Returns an iterator to the last element
		// ----------------------------------------------------------------
		CIterator Begin()
		{
			return Iterator(m_pFirstNode);
		}

		// ----------------------------------------------------------------
		// Name:		End
		// Description: Returns an iterator to the first element
		// ----------------------------------------------------------------
		CIterator End()
		{
			return Iterator(m_pLastNode);
		}

		// ----------------------------------------------------------------
		// Name:		Empty
		// Description: None
		// ----------------------------------------------------------------
		bool Empty() const
		{
			return m_ItemCount == 0;
		}

		// ----------------------------------------------------------------
		// Name:		Length
		// Description: None
		// ----------------------------------------------------------------
		int Length() const
		{
			return m_ItemCount;
		}

		// ----------------------------------------------------------------
		// Name:		Sort
		// Description: None
		// ----------------------------------------------------------------
		void Sort(bool (*_pfnCmp)(T,T))
		{
			for (Iterator i = Begin(); i != End() - 1;)
			{
				if (_pfnCmp(*(i + 1), *i))
				{
					T Temp = *i;
					*i = *(i + 1);
					*(i + 1) = Temp;
					
					i = Begin();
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
