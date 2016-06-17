// ----------------------------------------------------------------
// File: mod_pattern.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FModuleNote
// Description: N/A
// ----------------------------------------------------------------
class FModuleNote
{
public:
	FModuleNote() : m_Note(-1), m_iInstrument(-1), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0) { }

	uint8					GetEffectParam0()									const	{ return m_EffectParam >> 4; }
	uint8					GetEffectParam1()									const	{ return m_EffectParam & 0xF; }
	bool					IsEmpty()											const;

	int8					m_Note;
	int8					m_iInstrument;

	uint8					m_Effect;
	uint8					m_EffectParam;
	uint8					m_VolumeColumn;

	uint16					m_Index;
};

// ----------------------------------------------------------------
// Class:		FModulePattern
// Description: N/A
// ----------------------------------------------------------------
class FModulePattern
{
public:
	FModulePattern();
	~FModulePattern();

	void					Allocate(int nNotes);
	const FModuleNote&			GetNote(int Index);

	FModuleNote*					m_pNotes;
	uint16					m_nNotes;
	uint16					m_Length;
};
