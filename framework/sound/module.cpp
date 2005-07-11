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
//  Àþ -Tremolo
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
//  Àþ -Retrig Note
//  Àþ -Note Cut
//  Àþ -Note Delay
//  Àþ Fine Volume Slide Up
//  Àþ Fine Volume Slide Down
//  Àþ Pattern Delay
//
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include "soundserver.h"
#include "module.h"
#include "mixer.h"

using namespace NFramework;

uint16 PeriodTable[16][60] = {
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
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
static void LoadSample(NFoo::CInputStream &_rStream, CModule::CSample &_rSample)
{
	int8	Name[23] = { 0 };
	uint16	Length;
	uint8	Volume;
	uint8	FineTune;
	uint16	LoopStart;
	uint16	LoopLength;

	// Read
	_rStream.Read(Name, 22);
	_rStream.ReadBE(Length);
	_rStream.ReadBE(FineTune);
	_rStream.ReadBE(Volume);
	_rStream.ReadBE(LoopStart);
	_rStream.ReadBE(LoopLength);

	// Assign
	_rSample.m_Name	= Name;
	_rSample.m_FineTune = FineTune;
	_rSample.m_Volume = Volume;
	_rSample.m_Data.SetLength(Length * 2);
	_rSample.m_LoopStart = LoopStart * 2;
	_rSample.m_LoopEnd = _rSample.m_LoopStart + LoopLength * 2;

	if (_rSample.m_LoopEnd > _rSample.m_Data.Length())
		_rSample.m_LoopEnd = _rSample.m_Data.Length();

	if (LoopLength > 2)
		_rSample.m_PlayMode = ISoundServer::EPlayMode_Loop;
	else
		_rSample.m_PlayMode = ISoundServer::EPlayMode_Normal;
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CModule()
{
	m_Loaded = false;
	m_Playing = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::~CModule()
{
}

// ----------------------------------------------------------------
// Name:		ModEffectToInternal
// Description: None
// ----------------------------------------------------------------
void ModEffectToInternal(CModule::CNote &_rNote)
{
	if (_rNote.m_Effect == 0 && _rNote.m_EffectParam == 0)
	{
		_rNote.m_Effect = -1;
		return;
	}

	switch (_rNote.m_Effect)
	{
		case 0x0:
			_rNote.m_Effect = CModule::EEffect_Arpeggio;
			break;

		case 0x1:
			_rNote.m_Effect = CModule::EEffect_SlideUp;
			break;

		case 0x2:
			_rNote.m_Effect = CModule::EEffect_SlideDown;
			break;

		case 0x3:
			_rNote.m_Effect = CModule::EEffect_SlideTo;
			break;

        case 0x4:
			_rNote.m_Effect = CModule::EEffect_Vibrato;
			break;

		case 0x5:
			_rNote.m_Effect = CModule::EEffect_SlideTo_VolumeSlide;
			break;

		case 0x6:
			_rNote.m_Effect = CModule::EEffect_Vibrato_VolumeSlide;
			break;

//		case 0x7:
//			_rNote.m_Effect = CModule::EEffect_Tremolo;
//			break;

		case 0x8:
			_rNote.m_Effect = CModule::EEffect_Pan;
			break;

		case 0x9:
			_rNote.m_Effect = CModule::EEffect_SampleOffset;
			break;

		case 0xA:
			_rNote.m_Effect = CModule::EEffect_VolumeSlide;
			break;

		case 0xB:
			_rNote.m_Effect = CModule::EEffect_PatternJump;
			break;

		case 0xC:
			_rNote.m_Effect = CModule::EEffect_SetVolume;
			break;

		case 0xD:
			_rNote.m_Effect = CModule::EEffect_PatternBreak;
			break;

		case 0xF:
			_rNote.m_Effect = CModule::EEffect_SetSpeed;
			break;

		case 0xE:
			switch (_rNote.EffectParam0())
			{
				case 0x1:
					_rNote.m_Effect = CModule::EEffect_FineSlideUp;
					break;

				case 0x2:
					_rNote.m_Effect = CModule::EEffect_FineSlideDown;
					break;

				case 0x5:
					_rNote.m_Effect = CModule::EEffect_SetFineTune;
					break;

				case 0x6:
					_rNote.m_Effect = CModule::EEffect_PatternRepeat;
					break;

				case 0xA:
					_rNote.m_Effect = CModule::EEffect_FineVolumeSlideUp;
					break;

				case 0xB:
					_rNote.m_Effect = CModule::EEffect_FineVolumeSlideDown;
					break;

				case 0xE:
					_rNote.m_Effect = CModule::EEffect_PatternDelay;
					break;

				default:
					CLog::Write("  *** warning: unsupported effect '%x%x' used\n", _rNote.m_Effect, _rNote.EffectParam0());
			}

			_rNote.m_EffectParam &= 0xF;
			break;

		default:
			CLog::Write("  *** warning: unsupported effect '%x' used\n", _rNote.m_Effect);
	}
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CModule::Load(NFoo::CInputStream &_rStream)
{
	if (_rStream.IsReady() == false)
		return false;

	int NumSamples;
	int NumChannels;

	// Signature
	int8 Signature[4] = { 0 };

	_rStream.Seek(1080);
	_rStream.Read(Signature, 4);

	// 2 Channels
	if (!NFoo::StringCompare(Signature, "2CHN", 4))
	{
		NumSamples = 31;
		NumChannels = 2;
	}
	// 4 Channels
	else if(!NFoo::StringCompare(Signature, "M.K.", 4) ||
			!NFoo::StringCompare(Signature, "M!K!", 4) ||
			!NFoo::StringCompare(Signature, "FLT4", 4) ||
			!NFoo::StringCompare(Signature, "4CHN", 4))
	{
		NumSamples = 31;
		NumChannels = 4;
	}
	// 6 Channels
	else if(!NFoo::StringCompare(Signature, "6CHN", 4))
	{
		NumSamples = 31;
		NumChannels = 6;
	}
	// 8 Channels
	else if(!NFoo::StringCompare(Signature, "8CHN", 4) ||
			!NFoo::StringCompare(Signature, "CD81", 4))
	{
		NumSamples = 31;
		NumChannels = 8;
	}
	else
	{
		NumSamples = 15;
		NumChannels = 4;
	}

	// Allocate Channels
	m_Channels.SetLength(NumChannels);

	CMixerChannel *pChannels = ISoundServer::Instance().AllocateExtendedChannels(NumChannels);

	for (int i = 0; i < NumChannels; i++)
		m_Channels[i].m_pMixerChannel = pChannels + i;

	pChannels[0].m_Pan = -128;
	pChannels[1].m_Pan = -128;
	pChannels[2].m_Pan = 128;
	pChannels[3].m_Pan = 128;

	// Song Name
	int8 Name[21] = { 0 };

	_rStream.Seek(0);
	_rStream.Read(Name, 20);

	m_Name = Name;

	// Samples
	m_Samples.SetLength(NumSamples);

	for (int i = 0; i < m_Samples.Length(); i++)
		LoadSample(_rStream, m_Samples[i]);

	m_SongLength = _rStream.ReadBE<uint8>();
	_rStream.ReadBE<uint8>();

	// Pattern Order
	m_PatternOrders.SetLength(128);
	_rStream.Read(m_PatternOrders.LinearAddress(), 128);

	// Pattern Count
	int PatternCount = 0;

	for (int i = 0; i < 128; i++)
		if (m_PatternOrders[i] > PatternCount)
			PatternCount = m_PatternOrders[i];

	m_Patterns.SetLength(PatternCount + 1);

	// Old mod format doesn't have these signature bytes
	if (NumSamples != 15)
		_rStream.ReadBE<uint32>();

	// Pattern Data
	int NotesPerPattern = m_Channels.Length() * 64;

	for (int i = 0; i < m_Patterns.Length(); i++)
	{
		m_Patterns[i].m_Length = 64;
		m_Patterns[i].m_Notes.SetLength(NotesPerPattern);

		for (int j = 0; j < NotesPerPattern; j++)
		{
			CNote &rNote = m_Patterns[i].m_Notes[j];

			uint8 Bytes[4];
			_rStream.Read(Bytes, 4);

			rNote.m_Instrument = (Bytes[0] & 0xF0) + (Bytes[2] >> 4) - 1;
			rNote.m_Note = ((Bytes[0] & 0xF) << 8) + Bytes[1];
			rNote.m_Effect = Bytes[2] & 0xF;
			rNote.m_EffectParam = Bytes[3];

			// Convert effects
			ModEffectToInternal(rNote);

			// Convert amiga period to note
			if (rNote.m_Note > 0)
			{
				int Note = -1;

				for (int k = 0; k < 60; k++)
					if (rNote.m_Note >= PeriodTable[0][k] - 1 && rNote.m_Note <= PeriodTable[0][k] + 1)
					{
						Note = k;
						break;
					}

				if (Note != -1)
					rNote.m_Note = Note;
				else
					CLog::Write("  *** warning: no matching note found for period '%d'\n", rNote.m_Note);
			}
		}
	}

	// Sample Data
	for (int i = 0; i < m_Samples.Length(); i++)
	{
		for (int j = 0; j < m_Samples[i].m_Data.Length(); j++)
		{
			int8 Data;
			_rStream.Read(&Data, 1);

			m_Samples[i].m_Data[j] = Data << 7;
		}
	}

	m_Loaded = true;
	m_Playing = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CModule::Reset()
{
	SetBPM(125);
	m_Speed = 6;
	m_Tick = 0;

	m_CurrentRow = 0;
	m_CurrentPattern = m_PatternOrders[0];
	m_PatternCounter = 0;
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
	m_PatternDelay = 0;

	for (int i = 0; i < m_Channels.Length(); i++)
		m_Channels[i].Reset();
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
void CModule::Start()
{
	if (m_Loaded)
	{
		Reset();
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
		m_Playing = false;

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
		{
			ProcessRow();
			m_Tick++;
		}
		else
		{
			ProcessEffects();
			m_Tick++;
		}

		if (m_Tick >= m_Speed)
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

	uint8	PostEffect = 0;
	uint16	PostEffectParam = 0;

	int CurrentNote = m_CurrentRow * m_Channels.Length();

	for (int i = 0; i < m_Channels.Length(); i++)
	{
		const CNote &Note = m_Patterns[m_CurrentPattern].m_Notes[CurrentNote];
		CChannel &rChannel = m_Channels[i];
		int Period = 0;

		rChannel.m_Effect = Note.m_Effect;
		rChannel.m_EffectParam = Note.m_EffectParam;

		uint8 EffectParam0 = Note.m_EffectParam >> 4;
		uint8 EffectParam1 = Note.m_EffectParam & 0xF;

		// Has instrument number?
		if (Note.m_Instrument != -1)
		{
			rChannel.m_Instrument = Note.m_Instrument;
			rChannel.m_FineTune = m_Samples[Note.m_Instrument].m_FineTune;
			rChannel.m_Volume = m_Samples[Note.m_Instrument].m_Volume;
			rChannel.UpdateMixerVolume(rChannel.m_Volume);
		}

		// Has note?
		if (Note.m_Note > 0)
		{
			Period = PeriodTable[rChannel.m_FineTune][Note.m_Note];

			if (Note.m_Effect != EEffect_SlideTo && Note.m_Effect != EEffect_SlideTo_VolumeSlide)
			{
				rChannel.m_Note = Note.m_Note;
				rChannel.m_Period = Period;
				rChannel.UpdateMixerPeriod(rChannel.m_Period);

				if (rChannel.m_Instrument != -1)// && !(Note.m_Effect == 0xE && EffectParam0 == 0xD))
					rChannel.TriggSample(m_Samples[rChannel.m_Instrument]);
			}
		}

		// Effects
		switch (Note.m_Effect)
		{
			case EEffect_Arpeggio:
				break;

			case EEffect_SlideTo:
				rChannel.InitSlideTo(Period, Note.m_EffectParam);
				break;

			case EEffect_FineSlideUp:
				rChannel.m_Period -= EffectParam1;
				rChannel.UpdateMixerPeriod(rChannel.m_Period);
				break;

			case EEffect_FineSlideDown:
				rChannel.m_Period += EffectParam1;
				rChannel.UpdateMixerPeriod(rChannel.m_Period);
				break;

			case EEffect_FineVolumeSlideUp:
				rChannel.m_Volume += EffectParam1;
				rChannel.UpdateMixerVolume(rChannel.m_Volume);
				break;

			case EEffect_FineVolumeSlideDown:
				rChannel.m_Volume -= EffectParam1;
				rChannel.UpdateMixerVolume(rChannel.m_Volume);
				break;

			case EEffect_Vibrato:
			//case EEffect_Tremolo:
				rChannel.InitVibrato(EffectParam0, EffectParam1);
				break;

			case EEffect_SampleOffset:
				rChannel.m_pMixerChannel->SetPosition(Note.m_EffectParam * 0x100);
				break;

			case EEffect_SetFineTune:
				if (Note.m_Instrument != -1)
					m_Samples[Note.m_Instrument].m_FineTune = EffectParam1;					

				break;

			case EEffect_SetVolume:
				rChannel.m_Volume = Note.m_EffectParam;
				rChannel.UpdateMixerVolume(rChannel.m_Volume);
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

		CurrentNote++;
	}

	m_CurrentRow++;

	// Post Effect
	switch (PostEffect)
	{
		case EEffect_PatternJump:
			if (PostEffectParam < m_SongLength)
			{
				m_CurrentRow = 0;
				m_CurrentPattern = m_PatternOrders[PostEffectParam];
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
