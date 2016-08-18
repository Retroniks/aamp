// ----------------------------------------------------------------
// File: mod_pattern.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>

// ----------------------------------------------------------------
// Struct:		FModuleNote
// Description: N/A
// ----------------------------------------------------------------
struct FModuleNote
{
	FModuleNote() : m_Index(0), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0), m_NoteNumber(-1), m_iInstrument(-1) { }

	// Returns true if this note is empty and does nothing
	bool IsEmpty() const;
	// Returns the left-most effect param
	uint8 GetEffectParamX() const { return m_EffectParam >> 4; }
	// Returns the right-most effect param
	uint8 GetEffectParamY() const { return m_EffectParam & 0xF; }

	uint16 m_Index;			// Note index in the pattern
	uint8 m_Effect;			// Effect
	uint8 m_EffectParam;	// Effect param
	uint8 m_VolumeColumn;	// Volume column
	sint8 m_NoteNumber;		// Note number
	sint8 m_iInstrument;	// Instrument number
};

// ----------------------------------------------------------------
// Class:		FModulePattern
// Description: Only stores non-empty notes
// ----------------------------------------------------------------
class FModulePattern
{
public:
	FModulePattern();
	~FModulePattern();

	// Construct pattern from a number of notes
	void Construct(const FArray<FModuleNote>& Notes, int nRows);
	// Construct a pattern with no notes
	void ConstructEmpty(int nRows);
	// Returns the number of rows 
	int GetNumRows() const { return m_nRows; }
	// Returns the note by index
	const FModuleNote& GetNote(int Index, int& rCachedIndex) const;
	// Returns all non-empty notes
	const FArray<FModuleNote>& GetNotes() const { return m_Notes; }

private:
	FArray<FModuleNote> m_Notes;
	uint16 m_nRows;
};
