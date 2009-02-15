// ----------------------------------------------------------------
// File: gxd.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef PROFILE

#ifndef FRAMEWORK_GXD
#define FRAMEWORK_GXD

#include <framework/base/podarray.h>

namespace NFramework
{
	enum
	{
		GXD_OP_CLEAR,
		GXD_OP_DRAWBATCH,
		GXD_OP_SETFRAMEBUFFER
	};

	struct SGXDOperation
	{
		uint32	m_Id : 24;
		uint8	m_Operation;
		uint32	m_Params[4];
	};

	struct SGXDData
	{
		SGXDData() { Reset(); }
		~SGXDData() { }

		void Reset()
		{
			m_NumDrawCalls = 0;
			m_Operations.Clear();
		}

		bool	m_Enabled;
		int32	m_NumDrawCalls;
		int32	m_

		TPodArray<SGXDOperation> m_Operations;
	};

	void GXDPresentate(const SGXDData &);
}

#endif
#endif

