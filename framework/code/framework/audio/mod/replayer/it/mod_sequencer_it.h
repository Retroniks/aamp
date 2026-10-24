// ----------------------------------------------------------------
// File: mod_sequencer_it.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_replayer.h>
#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_it.h"

class FModuleChannel_IT;
class FModuleVirtualChannel_IT;

// ----------------------------------------------------------------
// Class:		FModuleSequencer_IT
// Description:	Impulse Tracker song flow and the slave channels it mixes
// ----------------------------------------------------------------
class FModuleSequencer_IT : public FModuleSequencer
{
public:
	static constexpr int MAX_PATTERNS = 200;							// Number of patterns, orders from 200 and up are the separator and the song end 0xFF
	static constexpr int ORDER_SEPARATOR = 0xFE;						// Order that separates the sections of the song (+++), which the song flow skips
	static constexpr int MIDI_CONFIGURATION_SIZE = (9 + 16 + 128) * 32; // Size of the MIDI configuration, 9 commands, 16 SFx macros and 128 Zxx macros of 32 characters each
	static constexpr int MIDI_COMMAND_START = 0x000;					// Offset of the start command in the MIDI configuration, sent when the song starts
	static constexpr int MIDI_COMMAND_TICK = 0x040;						// Offset of the tick command in the MIDI configuration, sent at the start of every tick
	static constexpr int MIX_FREQUENCY = 48000;							// Mix rate that the mix position follows
	static constexpr int MIDI_MACRO_SFX = 0x120;						// Offset of the 16 SFx macros in the MIDI configuration
	static constexpr int MIDI_MACRO_ZXX = 0x320;						// Offset of the 128 Zxx macros in the MIDI configuration

public:
	FModuleSequencer_IT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_IT();

	// Creates an Impulse Tracker host channel
	virtual FModuleChannel* CreateChannel() override;
	// Collects the slave channels, one per host channel in sample mode and 256 in instrument mode
	virtual void CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels) override;

	// Returns false if no order from iOrder plays a pattern
	virtual bool SetStartOrder(int iOrder) override;
	// Moves to the next row or order like the row tick of IT's UpdateData and reads the note memory of rows skipped by a jump
	virtual bool ResetRow() override;
	// Ends the song, which ResetRow found
	virtual bool SetNextOrder() override;
	// Updates the slave channels and steps their mix position of a tick
	virtual void ProcessVirtualChannels() override;

	// Set global volume (0 - 128) and recalculate the volume and pan of all slave channels, Vxx and Wxy in IT
	virtual void SetGlobalVolume(int GlobalVolume) override;
	// Moves to an order after the current row, Bxx in IT
	virtual void SetPatternJump(int iOrder) override;
	// Breaks to a row of the next order after the current row unless a pattern loop jumps back, Cxx in IT
	virtual void SetPatternBreak(int Row) override;
	// Jumps back to a row of the pattern after the current row, SBx in IT
	virtual void SetPatternRepeatPos(int Row) override;
	// Repeats the current row unless an earlier SEx on the row set the repeats
	virtual void SetPatternDelay(int Delay) override;

	// Add ticks to the current row
	void AddExtraTicks(int nTicks) { m_pState->AddExtraTicks(nTicks); }
	// Sends a macro of the MIDI configuration, MIDITranslate in IT. The driver only interprets the filter commands and the host and slave can be nullptr
	void SendMIDIMacro(const FModuleChannel_IT* pHost, FModuleVirtualChannel_IT* pSlave, int Input);
	// Returns the next value of IT's random generator, Random in IT
	uint8 GenerateRandom();

	// Sends the filter command of a type (0 for cutoff, 1 for resonance) and a value (0 - 127) of a host channel, SetFilterCutoff and SetFilterResonance in IT
	void SetFilter(const FModuleChannel_IT* pHost, FModuleVirtualChannel_IT* pSlave, int Type, int Value);
	// Sets the slave of the last new note that the envelopes with carry continue from, LastSlaveChannel in IT
	void SetLastSlave(const FModuleVirtualChannel_IT* pSlave) { m_pLastSlave = pSlave; }
	// Set ticks per row
	void SetSpeed(int Speed) { m_pState->SetSpeed(Speed); }
	// Set tempo (BPM)
	void SetTempo(int Tempo) { m_pState->SetTempo(Tempo); }

	// Returns the song
	const FModuleSong_IT* GetSong() const { return static_cast<const FModuleSong_IT*>(FModuleSequencer::GetSong()); }
	// Returns a slave channel
	FModuleVirtualChannel_IT* GetSlave(int iSlave) const { return m_Slaves[iSlave].GetPtr(); }
	// Returns the slave of the last new note that the envelopes with carry continue from
	const FModuleVirtualChannel_IT* GetLastSlave() const { return m_pLastSlave; }
	// Returns the number of slave channels
	int GetNumSlaves() const { return m_Slaves.GetNum(); }
	// Returns the row that plays, also during the repeats of a pattern delay
	int GetCurrentRow() const { return m_CurrentRow; }
	// Returns the global volume (0 - 128)
	int GetGlobalVolume() const { return m_GlobalVolume; }
	// Returns the tempo (BPM)
	int GetTempo() const { return m_pState->GetTempo(); }
	// Returns a filter parameter of the driver, the cutoff (0 - 127) of a host channel and 64 after it the resonance (0 - 127)
	uint8 GetFilterParameter(int iParameter) const { return m_aFilterParameters[iParameter]; }

	// Returns true if the notes play instruments
	bool IsInstrumentMode() const;

private:
	// Returns the first order from iOrder that plays a pattern or -1 at the end of the song. The search can wrap to order 0 once like IT2 does at the end of the song
	int FindOrder(int iOrder, bool bWrap = true) const;
	// Reads the note memory from the rows before the current row of a new pattern or a row that a jump moved to
	void SkipToRow();
	// Sends a byte to the driver, which only interprets the filter commands F0 F0 xx yy and FA, FC or FF to reset the filters, SendUARTOut in IT
	void SendMIDIByte(const FModuleChannel_IT* pHost, FModuleVirtualChannel_IT* pSlave, uint8 Data);
	// Turns the filters of all host channels off
	void ResetFilters();
	// Sets the MIDI configuration that IT2 uses for a song without one
	void SetDefaultMIDIConfiguration();

private:
	FArray<FModuleChannel_IT*> m_Hosts;									// Host channels in index order, owned by the replayer
	FArray<FUniquePtr<FModuleVirtualChannel_IT>> m_Slaves;				// Slave channels
	const FModuleVirtualChannel_IT* m_pLastSlave = nullptr;				// Slave of the last new note of the same instrument

	uint16 m_ProcessOrder = 0xFFFF;										// Order of the current row
	uint16 m_ProcessRow = 0xFFFE;										// Current row, 0xFFFE moves to the next order
	uint16 m_CurrentRow = 0;											// Row that plays
	uint16 m_BreakRow = 0;												// Row the next order starts at
	uint16 m_NumberOfRows = 0;											// Rows of the pattern read by the last SkipToRow
	uint16 m_DecodeExpectedPattern = 0xFFFE;							// Pattern of the last row read
	uint16 m_DecodeExpectedRow = 0xFFFE;								// Last row read
	uint16 m_RandomSeed1 = 0x1234;										// First seed of the random generator of IT
	uint16 m_RandomSeed2 = 0x5678;										// Second seed of the random generator of IT
	uint8 m_GlobalVolume;												// Global volume (0 - 128)
	uint8 m_aFilterParameters[2 * F_MOD_MAX_CHANNELS];					// Cutoff and resonance of the host channels
	uint8 m_LastMIDIByte = 0xFF;										// Last status byte, which is not sent again
	uint8 m_MIDIInterpretState = 0;										// Bytes of a filter command received
	uint8 m_MIDIInterpretType = 0;										// Type of the filter command, 0 for cutoff and 1 for resonance
	char m_aMIDIConfiguration[MIDI_CONFIGURATION_SIZE];					// Commands and macros of the MIDI configuration as text
	bool m_bPatternLooping = false;										// A pattern loop on the row jumps back
	bool m_bRowDelayOn = false;											// A pattern delay on the row set the repeats
	bool m_bEndOfSong = false;											// Set by ResetRow for SetNextOrder
};
