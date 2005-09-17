// ----------------------------------------------------------------
// File: module_channel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/math.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/softmixer/mixer.h>
#include "module.h"

using namespace NFramework;

// Rates used by amiga mod player
const int32 PAL		= 3546894;
const int32 NTSC	= 3579545;

// Used by MOD and XM files with amiga periods. Includes 16 finetunes used by MOD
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

// Sine Vibrato Table
static int16 SinVibratoTable[64] = {
	   0,   24,   49,   74,   97,  120,  141,  161,
	 180,  197,  212,  224,  235,  244,  250,  253,
	 255,  253,  250,  244,  235,  224,  212,  197,
	 180,  161,  141,  120,   97,   74,   49,   24,
	   0,  -24,  -49,  -74,  -97, -120, -141, -161,
	-180, -197, -212, -224, -235, -244, -250, -253,
	-255, -253, -250, -244, -235, -224, -212, -197,
	-180, -161, -141, -120,  -97,  -74,  -49,  -24
};

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Init(CModule *_pModule, CMixerChannel *_pChannel)
{
	m_pModule = _pModule;
	m_pMixerChannel = _pChannel;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Prepare()
{
	m_pMixerChannel->SetVolume(0);
	m_pMixerChannel->SetStereo(false);
	m_NoteNumber = -1;
	m_iInstrument = -1;
	m_pActiveInstrument = 0x0;
	m_pActiveSample = 0x0;
	m_Changes = EChange_Volume | EChange_Pan;
	m_Period = 0;
	m_Volume = 0;

	// Only reset pan in FastTracker mode
	if (m_pModule->m_Mode == EMode_FastTracker)
		m_Pan = 128;

	// Reset effects
	m_ArgeggioNotes = 0;
	m_PortaSpeed = 0;
	m_PortaNote = 0;
	m_PortaNoteSpeed = 0;
	m_VolumeSlideSpeed = 0;
	m_GlobalVolumeSlideSpeed = 0;
	m_PanSlideSpeed = 0;
	m_FinePortaSpeed = 0;
	m_ExtraFinePortaSpeed = 0;
	m_FineVolumeSlideSpeed = 0;
	m_VibratoPosition = 0;
	m_VibratoSpeed = 0;
	m_VibratoDepth = 0;
	m_TremoloPosition = 0;
	m_TremoloSpeed = 0;
	m_TremoloDepth = 0;
	m_SampleOffset = 0;
	m_Retrig = 0;
	m_MultiRetrigRate = 0;
	m_MultiRetrigVol = 0;
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;

	m_S3M_0VolOpts = 0;

	ResetTick();
	ResetNote();
	ResetInstrument();
}

// ----------------------------------------------------------------
// Name:		ResetNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetNote()
{
	m_pMixerChannel->ResetPosition();
}

// ----------------------------------------------------------------
// Name:		ResetInstrument
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetInstrument()
{
	if (m_pActiveSample)
	{
		m_Volume = m_pActiveSample->m_Volume;
		m_Changes |= EChange_Volume;

		if (m_pModule->m_Mode == EMode_FastTracker)
		{
			m_Pan = m_pActiveSample->m_Pan;
			m_Changes |= EChange_Pan;
		}
	}

	m_VibratoPosition = 0;

	m_InstVolEnvelopePosition = 0;
	m_InstPanEnvelopePosition = 0;
	m_InstVibPosition = 0;
	m_InstVibSweepPosition = 0;
	m_FadeOutVolume = 0x8000;
	m_EnvelopeVolume = 64;
	m_EnvelopePanning = 32;
	m_KeyOff = false;
}

// ----------------------------------------------------------------
// Name:		ResetTick
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetTick()
{
	if (m_VolumeAdd)
	{
		m_VolumeAdd = 0;
		m_Changes |= EChange_Volume;
	}

	if (m_PeriodAdd)
	{
		m_PeriodAdd = 0;
		m_Changes |= EChange_Period;
	}
}

// ----------------------------------------------------------------
// Name:		SetSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetSample(CSample *_pSample)
{
	// Volume and Pitch is assumed to already been set
	m_pMixerChannel->SetData(_pSample->m_pData, 0x0, _pSample->m_DataLength);
	m_pMixerChannel->SetPlayMode(_pSample->m_PlayMode);
	m_pMixerChannel->SetLoopStart(_pSample->m_LoopStart);
	m_pMixerChannel->SetLoopEnd(_pSample->m_LoopEnd);
}

// ----------------------------------------------------------------
// Name:		SetPeriod
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPeriod(int _Period)
{
	m_Period = _Period;
	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetVolume(int _Volume)
{
	m_Volume = _Volume;
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPan(int _Pan)
{
	m_Pan = _Pan;
	m_Changes |= EChange_Pan;
}

// ----------------------------------------------------------------
// Name:		TriggSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::TriggSample()
{
	if (m_pActiveSample->m_Valid == false)
	{
		StopSample();
		return;
	}

	m_pMixerChannel->Enable();
}

// ----------------------------------------------------------------
// Name:		StopSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::StopSample()
{
	m_pMixerChannel->Disable();
	m_Changes = 0;
}

// ----------------------------------------------------------------
// Name:		ComputePeriod
// Description: None
// ----------------------------------------------------------------
int CModule::CChannel::ComputePeriod(int Note, int FineTune)
{
	if (m_pModule->m_Mode == EMode_FastTracker)
	{
		// FastTracker
		if (m_pModule->m_PeriodScale == EPeriodScale_Amiga)
		{
			// Amiga Periods
			int16 Period;

			Period = AmigaPeriodTable[0][Note % 12] << 4 >> (Note / 12);

			// Interpolate for finetune
			if (FineTune > 0)
			{
				Note++;
				int16 NextPeriod = AmigaPeriodTable[0][Note % 12] << 4 >> (Note / 12);
				Period += (NextPeriod - Period) * FineTune >> 7;
			}
			else if (FineTune < 0)
			{
				Note--;
				int16 NextPeriod = AmigaPeriodTable[0][Note % 12] << 4 >> (Note / 12);
				Period += (NextPeriod - Period) * -FineTune >> 7;
			}

			return Period;
		}
		else
		{
			// Linear Periods
			return 7680 - (Note << 6) - (FineTune >> 1);
		}
	}
	else if (m_pModule->m_Mode == EMode_ScreamTracker)
	{
		// ScreamTracker
		return (AmigaPeriodTable[0][Note % 12] << 4 >> (Note / 12)) * 8363 / FineTune;
	}
	else
	{
		// Protracker
		return AmigaPeriodTable[FineTune][Note];
	}
}

// ----------------------------------------------------------------
// Name:		ComputeFrequency
// Description: None 
// ----------------------------------------------------------------
int CModule::CChannel::ComputeFrequency(int Period)
{
	if (m_pModule->m_Mode == EMode_FastTracker)
	{
		// FastTracker
		if (m_pModule->m_PeriodScale == EPeriodScale_Amiga)
			return 14317456 / Period;
		else
			return int(8363.0f * NFoo::pow(2.0f, fp32(6*12*16*4 - Period) / fp32(12*16*4))); // FIXME: use table
	}
	else if (m_pModule->m_Mode == EMode_ScreamTracker)
	{
		// ScreamTracker
		return 14317056 / Period;
	}
	else
	{
		// ProTracker
		return NTSC / Period;
	}
}

// ----------------------------------------------------------------
// Name:		ApplyChanges
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ApplyChanges()
{
	// Period
	if (m_Changes & EChange_Period && m_Period > 0)
	{
		int Period;

		if (m_PeriodAdd)
			Period = Max(1, m_Period + m_PeriodAdd);
		else
			Period = m_Period;

		m_pMixerChannel->SetFrequency(ComputeFrequency(Period));
	}

	// Volume
	if (m_Changes & EChange_Volume)
	{
		uint64 ChannelVolume;

		if (m_VolumeAdd)
			ChannelVolume = Clamp(int(m_Volume) + int(m_VolumeAdd), 0, 64);
		else
			ChannelVolume = m_Volume;

		int FinalVolume = uint64(uint32(m_pModule->m_MasterVolume) * uint32(m_pModule->m_GlobalVolume)) * uint64(uint32(m_FadeOutVolume) * uint32(m_EnvelopeVolume)) * ChannelVolume >> 32;
		m_pMixerChannel->SetVolume(FinalVolume);
	}

	// Pan
	if (m_Changes & EChange_Pan)
	{
		int32 FinalPan = m_Pan + ((m_EnvelopePanning - 32) * (128 - NMath::Abs(m_Pan - 128)) >> 5);
		m_pMixerChannel->SetPan(Clamp((FinalPan >> 1) - 64, -64, 64));
	}
	
	m_Changes = 0;
}			

// ----------------------------------------------------------------
// Name:		ProcessInstrument
// Description: Envelopes, Fade Out, Vibrato
// ----------------------------------------------------------------
void CModule::CChannel::ProcessInstrument()
{
	if (!m_pActiveInstrument || !m_pMixerChannel->IsEnabled())
		return;

	// Vibrato
	if (m_pActiveInstrument->m_VibRate && m_pActiveInstrument->m_VibDepth)
	{
		m_PeriodAdd += m_pActiveInstrument->ProcessVibrato(m_InstVibPosition, m_InstVibSweepPosition);
		m_Changes |= EChange_Period;
	}

	// Volume Fade Out
	if (m_KeyOff && m_FadeOutVolume && m_pActiveInstrument->m_FadeOut)
	{
		if (m_FadeOutVolume > m_pActiveInstrument->m_FadeOut)
		{
			m_FadeOutVolume -= m_pActiveInstrument->m_FadeOut;
			m_Changes |= EChange_Volume;
		}
		else
		{
			m_FadeOutVolume = 0;
			StopSample();
		}
	}

	// Volume Envelope
	if (m_pActiveInstrument->m_VolEnvelopeType)
	{
		m_EnvelopeVolume = m_pActiveInstrument->ProcessVolumeEnvelope(m_InstVolEnvelopePosition, m_KeyOff);
		m_Changes |= EChange_Volume;
	}

	// Panning Envelope
	if (m_pActiveInstrument->m_PanEnvelopeType)
	{
		m_EnvelopePanning = m_pActiveInstrument->ProcessPanningEnvelope(m_InstPanEnvelopePosition, m_KeyOff);
		m_Changes |= EChange_Pan;
	}
}

// ----------------------------------------------------------------
// Name:		PlayNote
// Description: None
// ----------------------------------------------------------------
int16 CModule::CChannel::PlayNote()
{
	int16 Period = 0;

	bool Portamento = m_Note.m_Effect == EEffect_PortaNote || m_Note.m_Effect == EEffect_VolumeSlide_PortaNote || m_Note.m_ExtEffect == EExtEffect_PortaNote;

	if (!Portamento)
	{
		// What sample is used to play this note on this instrument
		if (m_pModule->m_Mode == EMode_FastTracker)
		{
			m_pActiveInstrument = &m_pModule->m_Instruments[m_iInstrument];
			m_pActiveSample = m_pActiveInstrument->GetSampleForNote(m_NoteNumber);
		}

		m_InstVolEnvelopePosition = Min((int)m_InstVolEnvelopePosition, m_pActiveInstrument->m_VolEnvelopeTable.Length() - 1);
		m_InstPanEnvelopePosition = Min((int)m_InstPanEnvelopePosition, m_pActiveInstrument->m_PanEnvelopeTable.Length() - 1);
	}

	if (m_pActiveSample)
	{
		// Note to play
		int16 RealNote = m_NoteNumber + m_pActiveSample->m_RelativeNote;

		// Calculate period value from note number and finetune
		if (m_Note.m_Effect == EEffect_SetFineTune)
		{
			if (m_pModule->m_Mode == EMode_FastTracker)
				Period = ComputePeriod(RealNote, m_Note.m_EffectParam * 255 / 0xF - 128);
			else
				Period = ComputePeriod(RealNote, m_Note.m_EffectParam);
		}
		else
			Period = ComputePeriod(RealNote, m_pActiveSample->m_FineTune);

		if (!Portamento)
		{
			ResetNote();
			SetPeriod(Period);
			SetSample(m_pActiveSample);
			TriggSample();
		}
	}

	return Period;
}

// ----------------------------------------------------------------
// Name:		ProcessNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessNote(const CNote &Note, int8 &_rPostEffect, uint16 &_rPostEffectParam)
{
	int16 Period = 0, RealNote;
	uint8 EffectParam  = Note.m_EffectParam;
	uint8 EffectParam0 = EffectParam >> 4;
	uint8 EffectParam1 = EffectParam & 0xF;

	m_Note = Note;

	// Cut (when invalid instrument)
	if (Note.m_Note == ENote_Cut)
	{
		StopSample();
		return;
	}

	// Update channel instrument
	if (Note.m_iInstrument != -1)
	{
		m_iInstrument = Note.m_iInstrument;

		if (m_pModule->m_Mode == EMode_ProTracker || m_pModule->m_Mode == EMode_ScreamTracker)
		{
			// Immediately change sample
			m_pActiveInstrument = &m_pModule->m_Instruments[m_iInstrument];
			m_pActiveSample = m_pActiveInstrument->m_Samples[0];
		}
	}

	// Update channel note
	if (Note.m_Note != -1 && Note.m_Note != ENote_KeyOff && m_iInstrument != -1)
	{
		m_NoteNumber = Note.m_Note;

		if (m_Note.m_Effect != EEffect_NoteDelay)
			Period = PlayNote();
	}

	if (Note.m_Effect != EEffect_NoteDelay)
	{
		// Handle Key Off
		if (Note.m_Note == ENote_KeyOff || Note.m_Effect == EEffect_KeyOff)
		{
			m_KeyOff = true;

			if (m_pModule->m_Mode == EMode_FastTracker)
			{
				// It seems that FT2 resets instruments only when envelope is disabled
				if (m_pActiveInstrument && !m_pActiveInstrument->HasEnvelopes())
				{
					m_EnvelopeVolume = 0;
					m_Changes |= EChange_Volume;
		
					if (Note.m_iInstrument != -1)
						ResetInstrument();
					else
						StopSample();
				}
			}
			else
				StopSample();
		}
		else if (Note.m_iInstrument != -1)
			ResetInstrument();
	}

	// Extended effects (volume column)
	switch (m_Note.m_ExtEffect)
	{
		case -1:
			break;

		case EExtEffect_SetVolume:
			SetVolume(Note.m_ExtEffectParam);
			break;

		case EExtEffect_SetPan:
			SetPan(Note.m_ExtEffectParam);
			break;

		case EExtEffect_VolumeSlideDown:
			InitVolumeSlide(-Note.m_ExtEffectParam, false);
			break;

		case EExtEffect_VolumeSlideUp:
			InitVolumeSlide(Note.m_ExtEffectParam, false);
			break;

		case EExtEffect_FineVolumeSlideDown:
			DoFineVolumeSlide(-Note.m_ExtEffectParam);
			break;

		case EExtEffect_FineVolumeSlideUp:
			DoFineVolumeSlide(Note.m_ExtEffectParam);
			break;

		case EExtEffect_PanSlideLeft:
			InitPanSlide(-Note.m_ExtEffectParam);
			break;

		case EExtEffect_PanSlideRight:
			InitPanSlide(Note.m_ExtEffectParam);
			break;

		case EExtEffect_SetVibratoSpeed:
			InitVibrato(Note.m_ExtEffectParam, 0);
			break;

		case EExtEffect_Vibrato:
			InitVibrato(0, Note.m_ExtEffectParam);
			break;

		case EExtEffect_PortaNote:
			InitPortaNote(Period, Note.m_ExtEffectParam);
			break;
	}

	// Regular effects (effect column)
	switch (m_Note.m_Effect)
	{
		case -1:
			break;
		
		case EEffect_Arpeggio:
			if (!m_pActiveSample)
				m_Note.m_Effect = -1;
			else
				InitArpeggio(EffectParam);
			break;

		case EEffect_PortaUp:
			InitPorta(-EffectParam);
			break;

		case EEffect_PortaDown:
			InitPorta(EffectParam);
			break;

		case EEffect_PortaNote:
			InitPortaNote(Period, EffectParam);
			break;

		case EEffect_VolumeSlide:
		case EEffect_VolumeSlide_Vibrato:
		case EEffect_VolumeSlide_PortaNote:
		{
			int UpSpeed = EffectParam0;
			int DownSpeed = EffectParam1;

			if (UpSpeed && DownSpeed)
				m_Note.m_Effect = -1; // Disable effect
			else if (UpSpeed)
				InitVolumeSlide(UpSpeed, m_pModule->m_Mode != EMode_ProTracker);
			else
				InitVolumeSlide(-DownSpeed, m_pModule->m_Mode != EMode_ProTracker);

			break;
		}

		case EEffect_PanSlide:
		{
			int LeftSpeed = EffectParam0;
			int RightSpeed = EffectParam1;

			if (LeftSpeed && RightSpeed)
				m_Note.m_Effect = -1; // Disable effect
			else if (LeftSpeed)
				InitPanSlide(LeftSpeed);
			else
				InitPanSlide(-RightSpeed);

			break;
		}

		case EEffect_GlobalVolumeSlide:
		{
			int UpSpeed = EffectParam0;
			int DownSpeed = EffectParam1;

			if (UpSpeed && DownSpeed)
				m_Note.m_Effect = -1; // Disable effect
			else if (UpSpeed)
				InitGlobalVolumeSlide(UpSpeed);
			else
				InitGlobalVolumeSlide(-DownSpeed);

			break;
		}

		case EEffect_FinePortaUp:
			DoFinePorta(-EffectParam1);
			break;

		case EEffect_FinePortaDown:
			DoFinePorta(EffectParam1);
			break;

		case EEffect_ExtraFinePortaUp:
			DoExtraFinePorta(-EffectParam1);
			break;

		case EEffect_ExtraFinePortaDown:
			DoExtraFinePorta(EffectParam1);
			break;

		case EEffect_FineVolumeSlideUp:
			DoFineVolumeSlide(EffectParam1);
			break;

		case EEffect_FineVolumeSlideDown:
			DoFineVolumeSlide(-EffectParam1);
			break;

		case EEffect_Vibrato:
			InitVibrato(EffectParam0, EffectParam1);
			break;

		case EEffect_FineVibrato:
			InitFineVibrato(EffectParam0, EffectParam1);
			break;

		case EEffect_Tremolo:
			InitTremolo(EffectParam0, EffectParam1);
			break;

		case EEffect_SampleOffset:
			if (Note.m_Note != -1)
				DoSampleOffset(int32(m_Note.m_EffectParam) << 8);
			break;

		case EEffect_MultiRetrig:
			InitMultiRetrigNote(EffectParam1, EffectParam0);
			break;

		case EEffect_SetSpeed:
			m_pModule->m_Speed = m_Note.m_EffectParam;
			break;

		case EEffect_SetTempo:
			m_pModule->SetBPM(EffectParam);
			break;

		case EEffect_SetPan:
			SetPan(EffectParam);
			break;

		case EEffect_SetVolume:
			SetVolume(Clamp(EffectParam, 0, 64));
			break;

		case EEffect_SetGlobalVolume:
			for (int k = 0; k < m_pModule->m_Channels.Length(); k++)
				m_pModule->m_Channels[k].ReportChange(EChange_Volume);

			m_pModule->m_GlobalVolume = Clamp(EffectParam, 0, 64);
			break;

		case EEffect_SetEnvelopePosition:
			if (m_pActiveInstrument)
				m_InstVolEnvelopePosition = Min((int)EffectParam, m_pActiveInstrument->m_VolEnvelopeTable.Length() - 1);
			break;

		case EEffect_PatternJump:
			_rPostEffect = EEffect_PatternJump;
			_rPostEffectParam = EffectParam;
			break;

		case EEffect_PatternBreak:
			_rPostEffect = EEffect_PatternBreak;
			_rPostEffectParam = EffectParam0 * 10 + EffectParam1;
			break;

		case EEffect_PatternDelay:
			m_pModule->m_PatternDelay = EffectParam1;
			break;

		case EEffect_PatternRepeat:
		{
			int Ret;
			if ((Ret = DoPatternRepeat()) != -1)
			{
				_rPostEffect = EEffect_PatternRepeat;
				_rPostEffectParam = Ret;
			}

			break;
		}
	}

	// ScreamTracker 0 Volume Optimitzation
	if (m_pModule->m_Flags & EFlag_S3M_0VolOpts)
	{
		if (m_pMixerChannel->IsEnabled() && m_Volume == 0)
		{
			if (m_S3M_0VolOpts++ > 2)
			{
				StopSample();
				m_S3M_0VolOpts = 0;
			}
		}
		else
			m_S3M_0VolOpts = 0;
	}

	// Instrument properties
	ProcessInstrument();
}

// ----------------------------------------------------------------
// Name:		ProcessEffects
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessEffects()
{
	// Extended effects
	switch (m_Note.m_ExtEffect)
	{
		case -1:
			break;

		case EExtEffect_VolumeSlideDown:
		case EExtEffect_VolumeSlideUp:
			DoVolumeSlide();
			break;

		case EExtEffect_PanSlideLeft:
		case EExtEffect_PanSlideRight:
			DoPanSlide();
			break;

		case EExtEffect_Vibrato:
			DoVibrato();
			break;

		case EExtEffect_PortaNote:
			DoPortaNote();
			break;
	}

	// Effects
	switch (m_Note.m_Effect)
	{
		case -1:
			break;

		case EEffect_Arpeggio:
			DoArpeggio();
			break;

		case EEffect_PortaUp:
			DoPorta(-m_Note.m_EffectParam);
			break;

		case EEffect_PortaDown:
			DoPorta(m_Note.m_EffectParam);
			break;

		case EEffect_PortaNote:
			DoPortaNote();
			break;

		case EEffect_VolumeSlide:
			DoVolumeSlide();
			break;

		case EEffect_PanSlide:
			DoPanSlide();
			break;

		case EEffect_GlobalVolumeSlide:
			DoGlobalVolumeSlide();
			break;

		case EEffect_VolumeSlide_PortaNote:
			DoPortaNote();
			DoVolumeSlide();
			break;

		case EEffect_VolumeSlide_Vibrato:
			DoVibrato();
			DoVolumeSlide();
			break;

		case EEffect_Vibrato:
			DoVibrato();
			break;

		case EEffect_FineVibrato:
			DoFineVibrato();
			break;

		case EEffect_Tremolo:
			DoTremolo();
			break;

		case EEffect_Retrig:
			DoRetrig();
			break;

		case EEffect_MultiRetrig:
			DoMultiRetrig();
			break;

		case EEffect_NoteCut:
			DoNoteCut();
			break;

		case EEffect_NoteDelay:
			DoNoteDelay();
			break;
	}
}

// ----------------------------------------------------------------
// Name:		ResetPatternRepeat
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetPatternRepeat()
{
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
}

// ----------------------------------------------------------------
// Name:		InitArpeggio
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitArpeggio(int Notes)
{
	m_Changes |= EChange_Period;

	if (m_pModule->m_Mode != EMode_ScreamTracker)
		m_ArgeggioNotes = Notes;
	else if (Notes)
		m_ArgeggioNotes = Notes;
}

// ----------------------------------------------------------------
// Name:		InitPorta
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitPorta(int _Speed)
{
	if (_Speed)
	{
		m_PortaSpeed = _Speed;

		if (m_pModule->m_Mode != EMode_ProTracker)
			m_PortaSpeed <<= 2;
	}
}

// ----------------------------------------------------------------
// Name:		InitPortaNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitPortaNote(int _Period, int _Speed)
{
	if (_Period)
		m_PortaNote = _Period;

	if (_Speed)
	{
		m_PortaNoteSpeed = _Speed;

		if (m_pModule->m_Mode != EMode_ProTracker)
			m_PortaNoteSpeed <<= 2;
	}
}

// ----------------------------------------------------------------
// Name:		InitVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitVolumeSlide(int _Speed, bool _RememberLast)
{
	if (_RememberLast)
	{
		if (_Speed)
			m_VolumeSlideSpeed = _Speed;
	}
	else
		m_VolumeSlideSpeed = _Speed;

	// ScreamTracker 3.00 Volumes Slides
	if (m_pModule->m_Flags & EFlag_S3M_Slides)
		DoVolumeSlide();
}

// ----------------------------------------------------------------
// Name:		InitPanSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitPanSlide(int _Speed)
{
	if (_Speed)
		m_PanSlideSpeed = _Speed;
}

// ----------------------------------------------------------------
// Name:		InitGlobalVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitGlobalVolumeSlide(int _Speed)
{
	if (_Speed)
		m_GlobalVolumeSlideSpeed = _Speed;
}

// ----------------------------------------------------------------
// Name:		InitVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitVibrato(int _Speed, int _Depth)
{
	if (_Speed)
		m_VibratoSpeed = _Speed;

	if (_Depth)
		m_VibratoDepth = _Depth;

	int Depth = m_VibratoDepth;

	if (m_pModule->m_Mode != EMode_ProTracker)
		Depth <<= 2;

	m_Changes |= EChange_Period;
	m_PeriodAdd = Depth * SinVibratoTable[m_VibratoPosition] >> 7;
}

// ----------------------------------------------------------------
// Name:		InitFineVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitFineVibrato(int _Speed, int _Depth)
{
	if (_Speed)
		m_VibratoSpeed = _Speed;

	if (_Depth)
		m_VibratoDepth = _Depth;

	m_Changes |= EChange_Period;
	m_PeriodAdd = m_VibratoDepth * SinVibratoTable[m_VibratoPosition] >> 7;
}

// ----------------------------------------------------------------
// Name:		InitTremolo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitTremolo(int _Speed, int _Depth)
{
	if (_Speed)
		m_TremoloSpeed = _Speed;

	if (_Depth)
		m_TremoloDepth = _Depth;

	m_Changes |= EChange_Volume;
	m_VolumeAdd = m_TremoloDepth * SinVibratoTable[m_TremoloPosition] >> 6;
}

// ----------------------------------------------------------------
// Name:		InitMultiRetrigNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitMultiRetrigNote(int _Rate, int _Vol)
{
	if (_Rate)
		m_MultiRetrigRate = _Rate;

	if (_Vol)
		m_MultiRetrigVol = _Vol;
}

// ----------------------------------------------------------------
// Name:		DoArpeggio
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoArpeggio()
{
	int Note = m_NoteNumber + m_pActiveSample->m_RelativeNote;

	switch (m_pModule->m_Tick % 3)
	{
		case 0:
			m_pMixerChannel->SetFrequency(ComputeFrequency(ComputePeriod(Note, m_pActiveSample->m_FineTune)));
			break;

		case 1:
			m_pMixerChannel->SetFrequency(ComputeFrequency(ComputePeriod(Note + (m_ArgeggioNotes >> 4), m_pActiveSample->m_FineTune)));
			break;

		case 2:
			m_pMixerChannel->SetFrequency(ComputeFrequency(ComputePeriod(Note + (m_ArgeggioNotes & 0xF), m_pActiveSample->m_FineTune)));
			break;
	}
}

// ----------------------------------------------------------------
// Name:		DoPorta
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoPorta(int _Amount)
{
	// FIXME: this doesn't sound exactly like FT2 when sliding over variable type limits
	m_Period += m_PortaSpeed;

	if (m_Period < 1)
		m_Period = 1;

	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoPortaNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoPortaNote()
{
	if (m_Period < m_PortaNote)
	{
		m_Period += m_PortaNoteSpeed;

		if (m_Period > m_PortaNote)
			m_Period = m_PortaNote;
	}
	else if (m_Period > m_PortaNote)
	{
		m_Period -= m_PortaNoteSpeed;

		if (m_Period < m_PortaNote)
			m_Period = m_PortaNote;

		if (m_Period < 1)
			m_Period = 1;
	}

	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVolumeSlide()
{
	m_Volume = Clamp(m_Volume + m_VolumeSlideSpeed, 0, 64);
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		DoPanSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoPanSlide()
{
	m_Pan = Clamp(m_Pan + m_PanSlideSpeed, 0, 255);
	m_Changes |= EChange_Pan;
}

// ----------------------------------------------------------------
// Name:		DoGlobalVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoGlobalVolumeSlide()
{
	m_pModule->m_GlobalVolume = Clamp(m_pModule->m_GlobalVolume + m_GlobalVolumeSlideSpeed, 0, 64);

	for (int k = 0; k < m_pModule->m_Channels.Length(); k++)
		m_pModule->m_Channels[k].ReportChange(EChange_Volume);
}

// ----------------------------------------------------------------
// Name:		DoFinePorta
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoFinePorta(int _Speed)
{
	if (_Speed)
	{
		m_FinePortaSpeed = _Speed;

		if (m_pModule->m_Mode != EMode_ProTracker)
			m_FinePortaSpeed <<= 2;
	}

	m_Period = Max(1, m_Period + m_FinePortaSpeed);
	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoExtraFinePorta
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoExtraFinePorta(int _Speed)
{
	if (_Speed)
		m_ExtraFinePortaSpeed = _Speed;

	m_Period = Max(1, m_Period + m_ExtraFinePortaSpeed);
	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoFineVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoFineVolumeSlide(int _Speed)
{
	if (_Speed)
		m_FineVolumeSlideSpeed = _Speed;

	m_Volume = Clamp(m_Volume + m_FineVolumeSlideSpeed, 0, 64);
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		DoVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVibrato()
{
	int Depth = m_VibratoDepth;

	if (m_pModule->m_Mode != EMode_ProTracker)
		Depth <<= 2;

	m_Changes |= EChange_Period;
	m_PeriodAdd = Depth * SinVibratoTable[m_VibratoPosition] >> 7;
	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoFineVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoFineVibrato()
{
	m_Changes |= EChange_Period;
	m_PeriodAdd = m_VibratoDepth * SinVibratoTable[m_VibratoPosition] >> 7;
	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoTremolo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoTremolo()
{
	m_Changes |= EChange_Volume;
	m_VolumeAdd = m_TremoloDepth * SinVibratoTable[m_TremoloPosition] >> 6;
	m_TremoloPosition = (m_TremoloPosition + m_TremoloSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoSampleOffset
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSampleOffset(int _SampleOffset)
{
	if (!m_pActiveSample)
		return;

/*	if (m_pModule->m_Mode == EMode_ProTracker)
	{
		if (_SampleOffset)
		{
			// Stop if >= Loop End
			if (m_pSample->m_PlayMode != ISoundServer::EPlayMode_Normal)
			{
				if (_SampleOffset >= m_pSample->m_LoopEnd)
					m_pMixerChannel->Disable();
			}

			// Stop if >= Data Length
			if (_SampleOffset >= m_pSample->m_DataLength)
				m_pMixerChannel->Disable();

			// ProTracker
			m_pMixerChannel->SetPosition(_SampleOffset);
		}
	}
	else*/

	if (m_pModule->m_Mode == EMode_ScreamTracker)
	{
		if (_SampleOffset)
			m_SampleOffset = _SampleOffset;

		// Stop if >= Loop End
		if (m_pActiveSample->m_PlayMode != ISoundServer::EPlayMode_Normal)
		{
			while (m_SampleOffset >= m_pActiveSample->m_LoopEnd)
				m_SampleOffset -= m_pActiveSample->m_LoopEnd - m_pActiveSample->m_LoopStart;

			m_SampleOffset = Clamp(m_SampleOffset, 0, m_pActiveSample->m_DataLength);
		}
		else if (m_SampleOffset >= m_pActiveSample->m_DataLength)
			m_pMixerChannel->Disable();

		m_pMixerChannel->SetPosition(m_SampleOffset);
	}
	else
	{
		// FastTracker
		if (_SampleOffset)
			m_SampleOffset = _SampleOffset;

		// Stop if >= Loop End
		if (m_pActiveSample->m_PlayMode != ISoundServer::EPlayMode_Normal)
		{
			if (m_SampleOffset >= m_pActiveSample->m_LoopEnd)
				m_pMixerChannel->Disable();
		}

		// Stop if >= Data Length
		if (m_SampleOffset >= m_pActiveSample->m_DataLength)
			m_pMixerChannel->Disable();

		m_pMixerChannel->SetPosition(m_SampleOffset);
	}
}

// ----------------------------------------------------------------
// Name:		DoMultiRetrig
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoMultiRetrig()
{
	if (!m_MultiRetrigRate)
		return;

	if (m_pModule->m_Tick % (m_MultiRetrigRate) == m_MultiRetrigRate - 1)
	{
		m_pMixerChannel->ResetPosition();
		m_pMixerChannel->Enable();

		if (m_MultiRetrigVol)
		{
			switch (m_MultiRetrigVol) 
			{
				case 1:
					m_Volume--;
					break;
				case 2:
					m_Volume -= 2;
					break;
				case 3:
					m_Volume -= 4;
					break;
				case 4:
					m_Volume -= 8;
					break;
				case 5:
					m_Volume -= 16;
					break;
				case 6:
					m_Volume = m_Volume * 2 / 3;
					break;
				case 7:
					m_Volume >>= 1;
					break;
				case 9:
					m_Volume++;
					break;
				case 0xA:
					m_Volume += 2;
					break;
				case 0xB:
					m_Volume += 4;
					break;
				case 0xC:
					m_Volume += 8;
					break;
				case 0xD:
					m_Volume += 16;
					break;
				case 0xE:
					m_Volume = m_Volume * 3 / 2;
					break;
				case 0xF:
					m_Volume <<= 1;
					break;
			};

			m_Volume = Clamp(m_Volume, 0, 64);
			m_Changes |= EChange_Volume;
		}
	}
}


// ----------------------------------------------------------------
// Name:		DoRetrig
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoRetrig()
{
	if (m_Note.m_EffectParam && m_pModule->m_Tick % m_Note.m_EffectParam == 0)
	{
		m_pMixerChannel->ResetPosition();
		m_pMixerChannel->Enable();
	}
}

// ----------------------------------------------------------------
// Name:		DoNoteCut
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoNoteCut()
{
	if (m_pModule->m_Tick == m_Note.m_EffectParam)
		m_pMixerChannel->Disable();
}

// ----------------------------------------------------------------
// Name:		DoNoteDelay
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoNoteDelay()
{
	if (m_pModule->m_Tick == m_Note.m_EffectParam)
	{
		if (m_Note.m_Note != ENote_KeyOff && m_iInstrument != -1)
			PlayNote();

		if (m_Note.m_iInstrument != -1)
			ResetInstrument();
	}
}

// ----------------------------------------------------------------
// Name:		DoPatternRepeat
// Description: None
// ----------------------------------------------------------------
int CModule::CChannel::DoPatternRepeat()
{
	int Res = -1;

	if (!m_Note.m_EffectParam)
	{
		// Set start position
		m_PatternRepeatStart = m_pModule->m_CurrentRow;
	}
	else if (m_PatternRepeatStart != -1)
	{
		// Set repeat count
		if (m_PatternRepeatCount == -1)
			m_PatternRepeatCount = m_Note.m_EffectParam;

		// Jump back
		if (m_PatternRepeatCount > 0)
			Res = m_PatternRepeatStart;

		// End of repeat
		if (--m_PatternRepeatCount == -1)
			m_PatternRepeatStart = -1;
	}

	return Res;
}
