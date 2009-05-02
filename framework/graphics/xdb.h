// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: xdb.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef D_CONF_PROFILE

#ifndef FRAMEWORK_XDB
#define FRAMEWORK_XDB

#include <framework/base/podarray.h>

namespace NFramework
{
	enum EXDBOperation
	{
		XDB_OP_CLEAR,
		XDB_OP_DRAWBATCH,
		XDB_OP_SETFRAMEBUFFER
	};

	struct SXDBOperation
	{
		uint8	m_Operation;
		uint32	m_Params[4];
	};

	struct SXDBData
	{
		SXDBData() { Reset(); }
		~SXDBData() { }

		void Reset()
		{
			m_NumDrawCalls = 0;
			m_Operations.Clear();
		}

		bool	m_bEnabled;
		int32	m_NumDrawCalls;

		TPodArray<SGXDOperation> m_Operations;
	};

	void XDBPresentate(const SXDBData &);
}

#endif
#endif

