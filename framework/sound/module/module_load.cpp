// ----------------------------------------------------------------
// File: module_load.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/func/stream.h>
#include <framework/func/vector.h>
#include "module.h"

using namespace NFramework;

namespace
{
	class CFormatHandler
	{
	public:
		~CFormatHandler()
		{
			m_Formats.DeleteAndClear();
		}

		CModuleFormat *GetFormat(const NFoo::CMime &rMime)
		{
			if(m_Formats.IsEmpty())
				Load();

			for (int i = 0; i < m_Formats.GetLength(); i++)
			{
				if (m_Formats[i]->CanHandle(rMime))
					return m_Formats[i];
			}

			return NULL;
		}

	private:
		TVector<CModuleFormat*> m_Formats;

		void Load()
		{
			NFoo::TDynamicArray<NFoo::NClassRegistry::CHandle*> Handles;
			NFoo::NClassRegistry::FindHandleByTag("moduleformat", Handles);

			for (int i = 0; i < Handles.Len(); i++)
			{
				CModuleFormat *pFormat = (CModuleFormat*)NFoo::NClassRegistry::CreateByHandle(Handles[i]);

				if (pFormat)
					m_Formats.InsertLast(pFormat);
			}
		}
	};

	CFormatHandler g_FormatHandler;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CModule::Load(NFoo::CInputStream &_rStream, CModuleInfo *_pModuleInfo)
{
	CModuleFormat *pFormat = g_FormatHandler.GetFormat(_rStream.GetMime());	

	if (!pFormat)
		return false;

	return pFormat->Load(_rStream, *this, _pModuleInfo);
}
