// ----------------------------------------------------------------
// File: shared_ptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SHARED_PTR
#define FRAMEWORK_SHARED_PTR

template <class T> class CWeakPtr;

template <class T>
class CSharedPtr
{
	friend class CWeakPtr<T>;

public:
	CSharedPtr() : m_pPtr(0), m_RefCount(Null()) { IncRef(); }
	~CSharedPtr() { DecRef(); }

	CSharedPtr(const CSharedPtr<T>& o) : m_pPtr(o.m_pPtr), m_RefCount(o.m_RefCount) { IncRef(); }
	CSharedPtr(T* p) : m_pPtr(p), m_RefCount(new uintr(1)) { }
	explicit CSharedPtr(const CWeakPtr<T>& w) : m_pPtr(w.m_pPtr), m_RefCount(w.m_RefCount) { IncRef(); }

	CSharedPtr<T>& operator=(const CSharedPtr<T>& o)
	{
		if (m_pPtr == o.m_pPtr)
			return *this;
		DecRef();
		m_pPtr = o.m_pPtr;
		m_RefCount = o.m_RefCount;
		IncRef();
		return *this;
	}

	T* Get() { return m_pPtr; }
	T* operator -> () { return m_pPtr; }
	T& operator * ()  { return *m_pPtr; }

	const T* get() const { return m_pPtr; }
	const T* operator -> () const { return m_pPtr; }
	const T& operator * () const { return *m_pPtr; }

	bool operator == (const CSharedPtr<T>& o) const { return m_pPtr == o.m_pPtr; }
	bool operator != (const CSharedPtr<T>& o) const { return m_pPtr != o.m_pPtr; }
	bool operator < (const CSharedPtr<T>& o) const { return m_pPtr < o.m_pPtr; }    

	uintr GetRefm_RefCount() const { return *m_RefCount; }

private:
	T* m_pPtr;
	uintr* m_RefCount;

	// special case, null pointer
	static uintr* Null() { static uintr nil_m_RefCounter(1); return &nil_m_RefCounter; }

	void DecRef() { if (--(*m_RefCount) == 0) { delete m_pPtr; delete m_RefCount; }} 
	void IncRef() { ++(*m_RefCount); }
};

template <class T>
class CWeakPtr
{
	friend class CSharedPtr<T>;

public:
	CWeakPtr() : m_pPtr(0), m_RefCount(CSharedPtr<T>::Null()) {}
	explicit CWeakPtr(const CSharedPtr<T>& s) : m_pPtr(s.m_pPtr), m_RefCount(s.m_RefCount) {}

	bool Expired() const { return m_RefCount <= 0; }
	CSharedPtr<T> Lock() const { return CSharedPtr<T>(*this); }

	T* Get() { return m_pPtr; }
	T* operator -> () { return m_pPtr; }
	T& operator * ()  { return *m_pPtr; }

	const T* Get() const { return m_pPtr; }
	const T* operator -> () const { return m_pPtr; }
	const T& operator * () const { return *m_pPtr; }

	bool operator == (const CSharedPtr<T>& o) const { return m_pPtr == o.m_pPtr; }
	bool operator != (const CSharedPtr<T>& o) const { return m_pPtr != o.m_pPtr; }
	bool operator < (const CSharedPtr<T>& o) const { return m_pPtr < o.m_pPtr; }    

	uintr GetRefm_RefCount() const { return *m_RefCount; }

private:
	T* m_pPtr;
	uintr* m_RefCount;
};

#endif
