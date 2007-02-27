// ----------------------------------------------------------------
// File: shared_ptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SHARED_PTR
#define FRAMEWORK_SHARED_PTR

template <class T> class TWeakPtr;

template <class T>
class TSharedPtr
{
	friend class TWeakPtr<T>;

public:
	TSharedPtr() : m_pPtr(0), m_RefCount(Null()) { IncRef(); }
	~TSharedPtr() { DecRef(); }

	TSharedPtr(const TSharedPtr<T>& o) : m_pPtr(o.m_pPtr), m_RefCount(o.m_RefCount) { IncRef(); }
	TSharedPtr(T* p) : m_pPtr(p), m_RefCount(new uintr(1)) { }
	explicit TSharedPtr(const TWeakPtr<T>& w) : m_pPtr(w.m_pPtr), m_RefCount(w.m_RefCount) { IncRef(); }

	TSharedPtr<T>& operator=(const TSharedPtr<T>& o)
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

	bool operator == (const TSharedPtr<T>& o) const { return m_pPtr == o.m_pPtr; }
	bool operator != (const TSharedPtr<T>& o) const { return m_pPtr != o.m_pPtr; }
	bool operator < (const TSharedPtr<T>& o) const { return m_pPtr < o.m_pPtr; }    

	uintr GetRefCount() const { return *m_RefCount; }

private:
	T* m_pPtr;
	uintr* m_RefCount;

	// special case, null pointer
	static uintr* Null() { static uintr nil_m_RefCounter(1); return &nil_m_RefCounter; }

	void DecRef() { if (--(*m_RefCount) == 0) { delete m_pPtr; delete m_RefCount; }} 
	void IncRef() { ++(*m_RefCount); }
};

template <class T>
class TWeakPtr
{
	friend class TSharedPtr<T>;

public:
	TWeakPtr() : m_pPtr(0), m_RefCount(TSharedPtr<T>::Null()) {}
	explicit TWeakPtr(const TSharedPtr<T>& s) : m_pPtr(s.m_pPtr), m_RefCount(s.m_RefCount) {}

	bool Expired() const { return m_RefCount <= 0; }
	TSharedPtr<T> Lock() const { return TSharedPtr<T>(*this); }

	T* Get() { return m_pPtr; }
	T* operator -> () { return m_pPtr; }
	T& operator * ()  { return *m_pPtr; }

	const T* Get() const { return m_pPtr; }
	const T* operator -> () const { return m_pPtr; }
	const T& operator * () const { return *m_pPtr; }

	bool operator == (const TSharedPtr<T>& o) const { return m_pPtr == o.m_pPtr; }
	bool operator != (const TSharedPtr<T>& o) const { return m_pPtr != o.m_pPtr; }
	bool operator < (const TSharedPtr<T>& o) const { return m_pPtr < o.m_pPtr; }    

	uintr GetRefCount() const { return *m_RefCount; }

private:
	T* m_pPtr;
	uintr* m_RefCount;
};

#endif
