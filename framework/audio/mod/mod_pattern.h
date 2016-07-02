// ----------------------------------------------------------------
// File: mod_pattern.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>

// ----------------------------------------------------------------
// Class:		FModuleNote
// Description: N/A
// ----------------------------------------------------------------
class FModuleNote
{
public:
	FModuleNote() : m_Index(0), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0), m_NoteNumber(-1), m_iInstrument(-1) { }

	uint8 GetEffectParam0() const { return m_EffectParam >> 4; }
	uint8 GetEffectParam1() const { return m_EffectParam & 0xF; }
	bool IsEmpty() const;

	uint16 m_Index;
	uint8 m_Effect;
	uint8 m_EffectParam;
	uint8 m_VolumeColumn;
	sint8 m_NoteNumber;
	sint8 m_iInstrument;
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

	void Construct(const FArray<FModuleNote>& Notes, int Length);
	void ConstructEmpty(int Length);

	const FModuleNote& GetNote(int Index, int& rCachedIndex) const;
	int GetLength() const { return m_Length; }

private:
	FArray<FModuleNote> m_Notes;
	uint16 m_Length;
};
