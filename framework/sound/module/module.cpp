// ----------------------------------------------------------------
// File: module.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/audioserver.h>
#include <framework/sound/mixer/mixer.h>
#include "module.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CModule() : m_pMixerVoices(0x0)
{
	m_Ready			= false;
	m_Playing		= false;
	m_Flags			= 0;
	m_PeriodScale	= -1;
	m_MasterVolume	= 64;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::~CModule()
{
}

// ----------------------------------------------------------------
// Name:		AllocateChannels
// Description: None
// ----------------------------------------------------------------
void CModule::AllocateChannels(int Num)
{
	m_Channels.SetLength(Num);

	m_pMixerVoices = CAudioServer::GetInstance().AllocateVoices(Num);

	for (int i = 0; i < Num; i++)
		m_Channels[i].Init(this, &m_pMixerVoices->GetVoice(i));
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::Prepare()
{
	TStaticVector<int16> LastInst(m_Channels.GetLength());
	TStaticVector<int16> LastValidInst(m_Channels.GetLength());

	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		LastInst[i] = -1;
		LastValidInst[i] = -1;
	}

	// Kill invalid notes/instruments... featuring messy code
	for (int i = 0; i < m_PatternOrders.GetLength(); i++)
	{
		int iPattern = m_PatternOrders[i];

		if (!m_Patterns.IsValidIndex(iPattern))
		{
			// Invalid order
			m_PatternOrders.EraseByIndex(i--);
			continue;
		}

		CPattern &rPattern = m_Patterns[iPattern];

		for (int j = 0; j < rPattern.m_Notes.GetLength(); j++)
		{
			int Note		= rPattern.m_Notes[j].m_Note;
			int iInstrument = rPattern.m_Notes[j].m_iInstrument;
			int iChannel	= j % m_Channels.GetLength();

			// Instrument number but no note
			if (iInstrument != -1 && Note == -1)
			{
				// If there is an invalid instrument number or invalid instrument
				if (!m_Instruments.IsValidIndex(iInstrument) || !m_Instruments[iInstrument].m_Valid || m_Instruments[iInstrument].m_Samples.IsEmpty())
				{
					if (m_Mode == EMode_ProTracker)
					{
						rPattern.m_Notes[j].m_Note = ENote_Cut;
						rPattern.m_Notes[j].m_iInstrument = -1;
					}
					else if (m_Mode == EMode_ScreamTracker)
						rPattern.m_Notes[j].m_iInstrument = -1;
					else if (m_Mode == EMode_FastTracker)
						rPattern.m_Notes[j].m_iInstrument = LastValidInst[iChannel];
				}
			}
			// Note but no instrument number
			else if (iInstrument == -1 && Note != -1)
			{
				/*
				if (Note != ENote_KeyOff)
				{
					if (!m_Instruments.IsValidIndex(LastInst[iChannel]) || !m_Instruments[LastInst[iChannel]].m_Valid)
					{
						rPattern.m_Notes[j].m_Note = ENote_Cut;
					}
					else
					if (!m_Instruments[LastInst[iChannel]].m_Samples.IsValidIndex(m_Instruments[LastInst[iChannel]].m_SampleTable[Note]) ||
						!m_Instruments[LastInst[iChannel]].m_Samples[m_Instruments[LastInst[iChannel]].m_SampleTable[Note]]->m_Valid)
					{
						rPattern.m_Notes[j].m_Note = ENote_Cut;
					}
				}
				*/
			}
			// Note and instrument number
			else if (iInstrument != -1 && Note != -1)
			{
				// If there is an invalid instrument number or invalid instrument
				if (!m_Instruments.IsValidIndex(iInstrument) || !m_Instruments[iInstrument].m_Valid)
				{
					if (Note != ENote_KeyOff)
					{
						if (m_Mode != EMode_ScreamTracker)
						{
							rPattern.m_Notes[j].m_Note = ENote_Cut;
							rPattern.m_Notes[j].m_iInstrument = -1;
						}
						else
							rPattern.m_Notes[j].m_iInstrument = -1;
					}
				}
				else if (Note != ENote_KeyOff)
				{
					// Valid instrument but invalid sample
					if (!m_Instruments[iInstrument].m_Samples.IsValidIndex(m_Instruments[iInstrument].m_SampleTable[Note]) ||
						!m_Instruments[iInstrument].m_Samples[m_Instruments[iInstrument].m_SampleTable[Note]]->m_Valid)
					{
						if (m_Mode != EMode_ScreamTracker)
						{
							rPattern.m_Notes[j].m_Note = ENote_Cut;
							rPattern.m_Notes[j].m_iInstrument = -1;
						}
						else
							rPattern.m_Notes[j].m_iInstrument = -1;
					}
				}
			}

			if (iInstrument != -1)
				LastInst[iChannel] = iInstrument;

			if (m_Instruments.IsValidIndex(iInstrument) && m_Instruments[iInstrument].m_Valid)
				LastValidInst[iChannel] = iInstrument;
		}
	}

	// Samples
	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		if (m_Instruments[i].m_Valid)
		{
			for (int j = 0; j < m_Instruments[i].m_Samples.GetLength(); j++)
				m_Instruments[i].m_Samples[j]->Prepare();
		}
		else
			m_Instruments[i].m_Samples.DeleteAndClear();
	}
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
void CModule::Start()
{
	if (m_Ready && m_PatternOrders.GetLength())
	{
		Stop();
		SetBPM(m_InitialBPM);

		m_Speed = m_InitialSpeed;;
		m_GlobalVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_CurrentPattern = m_PatternOrders[0];
		m_SongPosition = 0;
		m_PatternDelay = 0;

		for (int i = 0; i < m_Channels.GetLength(); i++)
			m_Channels[i].Prepare();

		m_Playing = true;
	}
}

// ----------------------------------------------------------------
// Name:		Stop
// Description: None
// ----------------------------------------------------------------
void CModule::Stop()
{
	m_Playing = false;

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i].StopSample();
}

// ----------------------------------------------------------------
// Name:		SetBPM
// Description: None
// ----------------------------------------------------------------
void CModule::SetBPM(int BPM)
{
	m_BPM = BPM;
}

// ----------------------------------------------------------------
// Name:		NextPattern
// Description: None
// ----------------------------------------------------------------
void CModule::NextPattern()
{
	// End of song?
	if (++m_SongPosition < m_PatternOrders.GetLength())
		m_CurrentPattern = m_PatternOrders[m_SongPosition];
	else
		Stop();

	m_CurrentRow = 0;

	if (!m_Patterns.IsValidIndex(m_CurrentPattern))
		Stop();

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i].ResetPatternRepeat();
}

// ----------------------------------------------------------------
// Name:		Player
// Description: None
// ----------------------------------------------------------------
void CModule::Player()
{
	if (m_Playing)
	{
		if (m_Tick == 0)
			ProcessRow();
		else
			ProcessTick();

		if (++m_Tick >= m_Speed + m_PatternDelay)
		{
			m_Tick = 0;
			m_PatternDelay = 0;
		}
	}
}

// ----------------------------------------------------------------
// Name:		ProcessRow
// Description: None
// ----------------------------------------------------------------
void CModule::ProcessRow()
{
	m_PostEffect = -1;

	int CurrentNote = m_CurrentRow * m_Channels.GetLength();

	// Process each channel/track
	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		const CNote &Note = m_Patterns[m_CurrentPattern].m_Notes[CurrentNote++];

		m_Channels[i].ResetTick();
		m_Channels[i].ProcessNote(Note);
	}

	// When all tracks are processed, apply changes
	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i].ApplyChanges();

	// Advance
	m_CurrentRow++;

	// Post Effect
	switch (m_PostEffect)
	{
		case -1:
			break;

		case EEffect_PatternJump:
			if (m_PostEffectParam < m_PatternOrders.GetLength())
			{
				m_CurrentRow = 0;
				m_SongPosition = m_PostEffectParam;
				m_CurrentPattern = m_PatternOrders[m_SongPosition];
			}
			break;

		case EEffect_PatternBreak:
			NextPattern();
			m_CurrentRow = m_PostEffectParam;
			break;

		case EEffect_PatternRepeat:
			m_CurrentRow = m_PostEffectParam;
			break;
	}

	// End of pattern?
	if (m_Playing && m_CurrentRow >= m_Patterns[m_CurrentPattern].m_Length)
		NextPattern();
}

// ----------------------------------------------------------------
// Name:		ProcessTick
// Description: None
// ----------------------------------------------------------------
void CModule::ProcessTick()
{
	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		m_Channels[i].ResetTick();
		m_Channels[i].ProcessInstrument();
		m_Channels[i].ProcessEffects();
		m_Channels[i].ApplyChanges();
	}
}
