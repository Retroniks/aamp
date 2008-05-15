// ----------------------------------------------------------------
// File: rtti.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RTTI
#define FRAMEWORK_RTTI

#include "hash.h"

#define RTTI_SINGLE_INHERITANCE(ThisClass, BaseClass)						\
static int TYPE_ID()														\
{																			\
	static const int Id( GetHash(#ThisClass) );								\
	return Id;																\
}																			\
virtual int GetTypeId() const												\
{																			\
	return ThisClass::TYPE_ID();											\
}																			\
virtual bool IsType(const TTypeID& id) const								\
{																			\
	if (id == ThisClass::TYPE_ID())											\
		return true;														\
	return BaseClass::IsType( id );											\
}																			\

#define RTTI_DOUBLE_INHERITANCE( ThisClass, BaseClass1, BaseClass2 )				\
static const CRtti::TTypeID& TYPE_ID() {									\
	static const CRtti::TTypeID s_type_id( #ThisClass );						\
	return s_type_id;														\
}																			\
virtual const CRtti::TTypeID& GetTypeId() const {							\
	return ThisClass::TYPE_ID();												\
}																			\
virtual bool IsType( const TTypeID& id ) const {							\
	if( id == ThisClass::TYPE_ID() )											\
		return true;														\
	if( BaseClass1::IsType( id ) || BaseClass2::IsType( id ) )				\
		return true;														\
	return false;															\
}																			\

class CRtti
{
public:
	virtual ~CRtti() { }

	struct SRttiTAG{
		static int symbol_table_id() { return 0x22DA57DA; }
		static const int s_chunk_size = 1000;		
	};

	typedef ava::idstring< SRttiTAG > TTypeID;

	static const TTypeID& TYPE_ID() {
		static const TTypeID s_type_id( "CRtti" );
		return s_type_id;
	}
	virtual const TTypeID& GetTypeId() const {
		return CRtti::TYPE_ID();
	}
	virtual bool IsType( const TTypeID& id ) const {
		if( id == CRtti::TYPE_ID() )
			return true;
		return false;
	}

};


template< typename T >
T* rtti_cast( CRtti* rtti_obj )
{
	if( !rtti_obj || !rtti_obj->IsType( T::TYPE_ID() ) )
		return 0x0;
	return static_cast< T* >( rtti_obj );
}

template< typename T >
const T* rtti_cast( const CRtti* rtti_obj )
{
	if( !rtti_obj || !rtti_obj->IsType( T::TYPE_ID() ) )
		return 0x0;
	return static_cast< const T* >( rtti_obj );
}


#endif // __RTTI_H_INCLUDED
