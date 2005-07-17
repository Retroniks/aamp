// ----------------------------------------------------------------
// File: module.cpp
//
//  Supported:
//  þ 4,6,8 Channels MOD's
//  þ Effects
//  Àþ Arppegio
//  Àþ Slide Up
//  Àþ Slide Down
//  Àþ Slide To Note
//  Àþ Vibrato
//  Àþ Slide To Note + Volume Slide
//  Àþ Slide To Note + Vibrato
//  Àþ Tremolo
//  Àþ Sample Offset
//  Àþ Volume Slide
//  Àþ Pattern Jump
//  Àþ Set Volume
//  Àþ Pattern Break
//  Àþ Set Speed
//  Àþ Set BPM
//  Àþ Fine Slide Up
//  Àþ Fine Slide Down
//  Àþ Set Fine Tune
//  Àþ Pattern Repeat
//  Àþ Retrig Note
//  Àþ Note Cut
//  Àþ Note Delay
//  Àþ Fine Volume Slide Up
//  Àþ Fine Volume Slide Down
//  Àþ Pattern Delay
//
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/mixer.h>
#include "module.h"

using namespace NFramework;

uint16 AmigaPeriodTable[16][60] = {
	{1712, 1616, 1524, 1440, 1356, 1280, 1208, 1140, 1076, 1016, 960 , 906,		// Finetune 0
     856 , 808 , 762 , 720 , 678 , 640 , 604 , 570 , 538 , 508 , 480 , 453,
     428 , 404 , 381 , 360 , 339 , 320 , 302 , 285 , 269 , 254 , 240 , 226,
     214 , 202 , 190 , 180 , 170 , 160 , 151 , 143 , 135 , 127 , 120 , 113,
	 107 , 101 , 95  , 90  , 85  , 80  , 75  , 71  , 67  , 63  , 60  , 56 },	// Finetune +1
	{1700, 1604, 1514, 1430, 1348, 1274, 1202, 1134, 1070, 1010, 954 , 900,
     850 , 802 , 757 , 715 , 674 , 637 , 601 , 567 , 535 , 505 , 477 , 450,
     425 , 401 , 379 , 357 , 337 , 318 , 300 , 284 , 268 , 253 , 239 , 225,
     213 , 201 , 189 , 179 , 169 , 159 , 150 , 142 , 134 , 126 , 119 , 113,
	 106 , 100 , 94  , 89  , 84  , 79  , 75  , 71  , 67  , 63  , 59  , 56 },	// Finetune +2
	{1688, 1592, 1504, 1418, 1340, 1264, 1194, 1126, 1064, 1004, 948 , 894,
     844 , 796 , 752 , 709 , 670 , 632 , 597 , 563 , 532 , 502 , 474 , 447,
     422 , 398 , 376 , 355 , 335 , 316 , 298 , 282 , 266 , 251 , 237 , 224,
     211 , 199 , 188 , 177 , 167 , 158 , 149 , 141 , 133 , 125 , 118 , 112,
	 105 , 99  , 94  , 88  , 83  , 79  , 74  , 70  , 66  , 62  , 59  , 56 },	// Finetune +3
	{1676, 1582, 1492, 1408, 1330, 1256, 1184, 1118, 1056, 996 , 940 , 888,
     838 , 791 , 746 , 704 , 665 , 628 , 592 , 559 , 528 , 498 , 470 , 444,
     419 , 395 , 373 , 352 , 332 , 314 , 296 , 280 , 264 , 249 , 235 , 222,
     209 , 198 , 187 , 176 , 166 , 157 , 148 , 140 , 132 , 125 , 118 , 111,
	 104 , 99  , 93  , 88  , 83  , 78  , 74  , 70  , 66  , 62  , 59  , 55 },	// Finetune +4
	{1664, 1570, 1482, 1398, 1320, 1246, 1176, 1110, 1048, 990 , 934 , 882,
     832 , 785 , 741 , 699 , 660 , 623 , 588 , 555 , 524 , 495 , 467 , 441,
     416 , 392 , 370 , 350 , 330 , 312 , 294 , 278 , 262 , 247 , 233 , 220,
     208 , 196 , 185 , 175 , 165 , 156 , 147 , 139 , 131 , 124 , 117 , 110,
	 104 , 98  , 92  , 87  , 82  , 78  , 73  , 69  , 65  , 62  , 58  , 55 },	// Finetune +5
	{1652, 1558, 1472, 1388, 1310, 1238, 1168, 1102, 1040, 982 , 926 , 874,
     826 , 779 , 736 , 694 , 655 , 619 , 584 , 551 , 520 , 491 , 463 , 437,
     413 , 390 , 368 , 347 , 328 , 309 , 292 , 276 , 260 , 245 , 232 , 219,
     206 , 195 , 184 , 174 , 164 , 155 , 146 , 138 , 130 , 123 , 116 , 109,
	 103 , 97  , 92  , 87  , 82  , 77  , 73  , 69  , 65  , 61  , 58  , 54 },	// Finetune +6
	{1640, 1548, 1460, 1378, 1302, 1228, 1160, 1094, 1032, 974 , 920 , 868,
     820 , 774 , 730 , 689 , 651 , 614 , 580 , 547 , 516 , 487 , 460 , 434,
     410 , 387 , 365 , 345 , 325 , 307 , 290 , 274 , 258 , 244 , 230 , 217,
     205 , 193 , 183 , 172 , 163 , 154 , 145 , 137 , 129 , 122 , 115 , 109,
	 102 , 96  , 91  , 86  , 81  , 77  , 72  , 68  , 64  , 61  , 57  , 54 },	// Finetune +7
	{1628, 1536, 1450, 1368, 1292, 1220, 1150, 1086, 1026, 968 , 914 , 862,
     814 , 768 , 725 , 684 , 646 , 610 , 575 , 543 , 513 , 484 , 457 , 431,
     407 , 384 , 363 , 342 , 323 , 305 , 288 , 272 , 256 , 242 , 228 , 216,
     204 , 192 , 181 , 171 , 161 , 152 , 144 , 136 , 128 , 121 , 114 , 108,
	 102 , 96  , 90  , 85  , 80  , 76  , 72  , 68  , 64  , 60  , 57  , 54 },	// Finetune -8
	{1814, 1712, 1616, 1524, 1440, 1356, 1280, 1208, 1140, 1076, 1016, 960,
     907 , 856 , 808 , 762 , 720 , 678 , 640 , 604 , 570 , 538 , 508 , 480,
     453 , 428 , 404 , 381 , 360 , 339 , 320 , 302 , 285 , 269 , 254 , 240,
     226 , 214 , 202 , 190 , 180 , 170 , 160 , 151 , 143 , 135 , 127 , 120,
	 113 , 107 , 101 , 95  , 90  , 85  , 80  , 75  , 71  , 67  , 63  , 60 },	// Finetune -7
	{1800, 1700, 1604, 1514, 1430, 1350, 1272, 1202, 1134, 1070, 1010, 954,
     900 , 850 , 802 , 757 , 715 , 675 , 636 , 601 , 567 , 535 , 505 , 477,
     450 , 425 , 401 , 379 , 357 , 337 , 318 , 300 , 284 , 268 , 253 , 238,
     225 , 212 , 200 , 189 , 179 , 169 , 159 , 150 , 142 , 134 , 126 , 119,
	 112 , 106 , 100 , 94  , 89  , 84  , 79  , 75  , 71  , 67  , 63  , 59 },	// Finetune -6
	{1788, 1688, 1592, 1504, 1418, 1340, 1264, 1194, 1126, 1064, 1004, 948,
     894 , 844 , 796 , 752 , 709 , 670 , 632 , 597 , 563 , 532 , 502 , 474,
     447 , 422 , 398 , 376 , 355 , 335 , 316 , 298 , 282 , 266 , 251 , 237,
     223 , 211 , 199 , 188 , 177 , 167 , 158 , 149 , 141 , 133 , 125 , 118,
	 111 , 105 , 99  , 94  , 88  , 83  , 79  , 74  , 70  , 66  , 62  , 59 },	// Finetune -5
	{1774, 1676, 1582, 1492, 1408, 1330, 1256, 1184, 1118, 1056, 996 , 940,
     887 , 838 , 791 , 746 , 704 , 665 , 628 , 592 , 559 , 528 , 498 , 470,
     444 , 419 , 395 , 373 , 352 , 332 , 314 , 296 , 280 , 264 , 249 , 235,
     222 , 209 , 198 , 187 , 176 , 166 , 157 , 148 , 140 , 132 , 125 , 118,
	 111 , 104 , 99  , 93  , 88  , 83  , 78  , 74  , 70  , 66  , 62  , 59 },	// Finetune -4
	{1762, 1664, 1570, 1482, 1398, 1320, 1246, 1176, 1110, 1048, 988 , 934,
     881 , 832 , 785 , 741 , 699 , 660 , 623 , 588 , 555 , 524 , 494 , 467,
     441 , 416 , 392 , 370 , 350 , 330 , 312 , 294 , 278 , 262 , 247 , 233,
     220 , 208 , 196 , 185 , 175 , 165 , 156 , 147 , 139 , 131 , 123 , 117,
	 110 , 104 , 98  , 92  , 87  , 82  , 78  , 73  , 69  , 65  , 61  , 58 },	// Finetune -3
	{1750, 1652, 1558, 1472, 1388, 1310, 1238, 1168, 1102, 1040, 982 , 926,
     875 , 826 , 779 , 736 , 694 , 655 , 619 , 584 , 551 , 520 , 491 , 463,
     437 , 413 , 390 , 368 , 347 , 328 , 309 , 292 , 276 , 260 , 245 , 232,
     219 , 206 , 195 , 184 , 174 , 164 , 155 , 146 , 138 , 130 , 123 , 116,
	 109 , 103 , 97  , 92  , 87  , 82  , 77  , 73  , 69  , 65  , 61  , 58 },	// Finetune -2
	{1736, 1640, 1548, 1460, 1378, 1302, 1228, 1160, 1094, 1032, 974 , 920,
     868 , 820 , 774 , 730 , 689 , 651 , 614 , 580 , 547 , 516 , 487 , 460,
     434 , 410 , 387 , 365 , 345 , 325 , 307 , 290 , 274 , 258 , 244 , 230,
     217 , 205 , 193 , 183 , 172 , 163 , 154 , 145 , 137 , 129 , 122 , 115,
	 108 , 102 , 96  , 91  , 86  , 81  , 77  , 72  , 68  , 64  , 61  , 57 },	// Finetune -1
	{1724, 1628, 1536, 1450, 1368, 1292, 1220, 1150, 1086, 1026, 968 , 914,
     862 , 814 , 768 , 725 , 684 , 646 , 610 , 575 , 543 , 513 , 484 , 457,
     431 , 407 , 384 , 363 , 342 , 323 , 305 , 288 , 272 , 256 , 242 , 228,
     216 , 203 , 192 , 181 , 171 , 161 , 152 , 144 , 136 , 128 , 121 , 114,
	 108 , 101 , 96  , 90  , 85  , 80  , 76  , 72  , 68  , 64  , 60  , 57 }
};

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CModule()
{
	m_Loaded = false;
	m_Playing = false;
	m_PeriodType = -1;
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
void CModule::AllocateChannels(int _Num)
{
	m_Channels.SetLength(_Num);

	CMixerChannel *pChannels = ISoundServer::Instance().AllocateExtendedChannels(_Num);

	for (int i = 0; i < _Num; i++)
	{
		m_Channels[i].SetModule(this);
		m_Channels[i].m_pMixerChannel = pChannels + i;
	}
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::Prepare()
{
	SetBPM(m_InitialBPM);
	m_Speed = m_InitialSpeed;;
	m_GlobalVolume = 64;

	m_Tick = 0;
	m_CurrentRow = 0;
	m_CurrentPattern = m_PatternOrders[0];
	m_PatternCounter = 0;
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
	m_PatternDelay = 0;

	for (int i = 0; i < m_Channels.Length(); i++)
		m_Channels[i].Prepare();
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
void CModule::Start()
{
	if (m_Loaded)
	{
		Stop();
		Prepare();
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

	for (int i = 0; i < m_Channels.Length(); i++)
		m_Channels[i].m_pMixerChannel->Disable();
}

// ----------------------------------------------------------------
// Name:		ComputePeriod
// Description: None
// ----------------------------------------------------------------
int CModule::ComputePeriod(int Note, int FineTune)
{
	if (m_PeriodType == EPeriodType_Amiga)
		return AmigaPeriodTable[FineTune][Note];
	else
		//return 10*12*16*4 - Note*16*4 - FineTune/2;
		return 7680 - (Note << 6) - (FineTune >> 1);
}

// ----------------------------------------------------------------
// Name:		ComputeFrequency
// Description: None
// ----------------------------------------------------------------
int CModule::ComputeFrequency(int Period)
{
	if (m_PeriodType == EPeriodType_Amiga)
		return int(3579545.25f / Period);
	else
		return int(8363.0f * NFoo::pow(2.0f, fp32(6*12*16*4 - Period) / fp32(12*16*4)));
}

// ----------------------------------------------------------------
// Name:		SetBPM
// Description: None
// ----------------------------------------------------------------
void CModule::SetBPM(int BPM)
{
	// Convert BPM to Hz
	m_TickFrequency = (BPM << 1) / 5;
}

// ----------------------------------------------------------------
// Name:		NextPattern
// Description: None
// ----------------------------------------------------------------
void CModule::NextPattern()
{
	// End of song?
	if (++m_PatternCounter >= m_SongLength)
		Stop();

	m_CurrentRow = 0;
	m_CurrentPattern = m_PatternOrders[m_PatternCounter];
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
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
			ProcessEffects();
		
		if (++m_Tick >= m_Speed)
			m_Tick = 0;
	}
}

// ----------------------------------------------------------------
// Name:		ProcessRow
// Description: None
// ----------------------------------------------------------------
void CModule::ProcessRow()
{
	// Don't do anything if pattern delay is on
	if (m_PatternDelay > 0)
	{
		m_PatternDelay--;
		return;
	}

	int8 PostEffect = -1;
	uint16 PostEffectParam = 0;

	int CurrentNote = m_CurrentRow * m_Channels.Length();

	// Process each channel/track
	for (int i = 0; i < m_Channels.Length(); i++)
	{
		const CNote &Note = m_Patterns[m_CurrentPattern].m_Notes[CurrentNote];
		CChannel &rChannel = m_Channels[i];

		bool  TriggSample = false;
		int16 Period = 0;
		uint8 EffectParam0 = Note.m_EffectParam >> 4;
		uint8 EffectParam1 = Note.m_EffectParam & 0xF;

		// Assign current note effect to the channel
		rChannel.m_Effect = Note.m_Effect;
		rChannel.m_EffectParam = Note.m_EffectParam;

		// Update channel instrument
		if (Note.m_iInstrument != -1)
			rChannel.m_pInstrument = &m_Instruments[Note.m_iInstrument];

		// Update channel note
		if (Note.m_Note != -1 && Note.m_Note != ENote_KeyOff && rChannel.m_pInstrument)
		{
			CLog::Write("Note\n");
			
			// What sample is used to play this note on this instrument
			rChannel.m_pSample = rChannel.m_pInstrument->GetSampleForNote(Note.m_Note);
			rChannel.ResetNote();

			int RealNote = Note.m_Note + rChannel.m_pSample->m_RelativeNote;

			// Calculate period value from note number and finetune
			Period = ComputePeriod(RealNote, rChannel.m_pSample->m_FineTune);

			if (Note.m_Effect != EEffect_SlideTo && Note.m_Effect != EEffect_SlideTo_VolumeSlide)
			{
				rChannel.m_Note = RealNote;
				rChannel.m_Period = Period;
				rChannel.UpdateMixerPeriod(rChannel.m_Period);
				rChannel.SetSample(rChannel.m_pSample);

				if (Note.m_Effect != EEffect_NoteDelay)
					TriggSample = true;
			}
		}

		// Reset instrument
		if (Note.m_iInstrument != -1)
			rChannel.ResetInstrument();

		// Envelopes
		rChannel.ProcessEnvelopes();

		// Key Off
		if (Note.m_Note == ENote_KeyOff)
		{
			CLog::Write("Key Off\n");
			rChannel.SetKeyOff();
		}

		// Update "tick 0" effects and init "tick >0" effects
		switch (Note.m_Effect)
		{
			case EEffect_SlideTo:
				rChannel.InitSlideTo(Period, Note.m_EffectParam);
				break;

			case EEffect_FineSlideUp:
			{
				int NewPeriod = rChannel.m_Period - EffectParam1;
				rChannel.m_Period = Max(1, NewPeriod);
				rChannel.UpdateMixerPeriod(rChannel.m_Period);
				break;
			}

			case EEffect_FineSlideDown:
			{
				int NewPeriod = rChannel.m_Period + EffectParam1;
				rChannel.m_Period = Max(1, NewPeriod);
				rChannel.UpdateMixerPeriod(rChannel.m_Period);
				break;
			}

			case EEffect_FineVolumeSlideUp:
			{
				int NewVolume = rChannel.m_Volume + EffectParam1;
				rChannel.m_Volume = Clamp(NewVolume, 0, 64);
				break;
			}

			case EEffect_FineVolumeSlideDown:
			{
				int NewVolume = rChannel.m_Volume - EffectParam1;
				rChannel.m_Volume = Clamp(NewVolume, 0, 64);
				break;
			}

			case EEffect_Vibrato:
			case EEffect_Tremolo:
				rChannel.InitVibrato(EffectParam0, EffectParam1);
				break;

			case EEffect_SampleOffset:
				if (Note.m_EffectParam)
					rChannel.m_SampleOffset = Note.m_EffectParam * 0x100;

				rChannel.m_pMixerChannel->SetPosition(rChannel.m_SampleOffset);
				break;

			case EEffect_SetFineTune:
				if (Note.m_iInstrument != -1) // only set finetune when instrument number is available?
					rChannel.m_pSample->m_FineTune = EffectParam1;					

				break;

			case EEffect_SetVolume:
				rChannel.m_Volume = Clamp(Note.m_EffectParam, 0, 64);
				break;

			case EEffect_SetSpeed:
				if (Note.m_EffectParam <= 0x1F)
				{
					// Speed
					if (Note.m_EffectParam == 0)
						m_Speed = 1;
					else
						m_Speed = Note.m_EffectParam;
				}
				else
				{
					// BPM
					SetBPM(Note.m_EffectParam);
				}
				break;

			case EEffect_PatternJump:
				PostEffect = EEffect_PatternJump;
				PostEffectParam = Note.m_EffectParam;
				break;

			case EEffect_PatternBreak:
				PostEffect = EEffect_PatternBreak;
				PostEffectParam = EffectParam0 * 10 + EffectParam1;
				break;

			case EEffect_PatternDelay:
				m_PatternDelay = EffectParam1;
				break;

			case EEffect_PatternRepeat:
				if (!EffectParam1)
				{
					// Set start position
					m_PatternRepeatStart = m_CurrentRow;
				}
				else if (m_PatternRepeatStart != -1)
				{
					// Set repeat count
					if (m_PatternRepeatCount == -1)
						m_PatternRepeatCount = EffectParam1;

					// Jump back
					if (m_PatternRepeatCount > 0)
						PostEffect = EEffect_PatternRepeat;

					// End of repeat
					if (--m_PatternRepeatCount == -1)
						m_PatternRepeatStart = -1;
				}

				break;
		}
		
		// Finaly, trigg sample
		if (TriggSample)
			rChannel.TriggSample();

		CurrentNote++;
	}

	m_CurrentRow++;

	// Post Effect
	switch (PostEffect)
	{
		case -1:
			break;

		case EEffect_PatternJump:
			if (PostEffectParam < m_SongLength)
			{
				m_CurrentRow = 0;
				m_PatternCounter = PostEffectParam;
				m_CurrentPattern = m_PatternOrders[m_PatternCounter];
			}
			break;

		case EEffect_PatternBreak:
			NextPattern();
			m_CurrentRow = PostEffectParam;
			break;

		case EEffect_PatternRepeat:
			m_CurrentRow = m_PatternRepeatStart;
			break;
	}

	// End of pattern?
	if (m_CurrentRow >= m_Patterns[m_CurrentPattern].m_Length)
		NextPattern();
}

// ----------------------------------------------------------------
// Name:		ProcessEffects
// Description: None
// ----------------------------------------------------------------
void CModule::ProcessEffects()
{
	for (int i = 0; i < m_Channels.Length(); i++)
		m_Channels[i].ProcessEffect(m_Tick);
}
