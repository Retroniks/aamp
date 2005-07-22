// ----------------------------------------------------------------
// File: module.cpp
//
//  Supported:
//  þ 2,4,6,8 Channels MOD's
//  þ 2-32 Channels XM's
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
//  Todo:
//  þ Automatic Instrument Vibrato, Volume Column
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/mixer.h>
#include "module.h"

using namespace NFramework;

// Rates used by amiga mod player
const fp32 PAL	= 3546894.60;
const fp32 NTSC	= 3579545.25;

// Note to amiga period translation table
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

// Triton's linear periods to frequency translation table (for XM modules)
static uint32 LinearFrequencyTable[768]= {
	535232,534749,534266,533784,533303,532822,532341,531861,
	531381,530902,530423,529944,529466,528988,528511,528034,
	527558,527082,526607,526131,525657,525183,524709,524236,
	523763,523290,522818,522346,521875,521404,520934,520464,
	519994,519525,519057,518588,518121,517653,517186,516720,
	516253,515788,515322,514858,514393,513929,513465,513002,
	512539,512077,511615,511154,510692,510232,509771,509312,
	508852,508393,507934,507476,507018,506561,506104,505647,
	505191,504735,504280,503825,503371,502917,502463,502010,
	501557,501104,500652,500201,499749,499298,498848,498398,
	497948,497499,497050,496602,496154,495706,495259,494812,
	494366,493920,493474,493029,492585,492140,491696,491253,
	490809,490367,489924,489482,489041,488600,488159,487718,
	487278,486839,486400,485961,485522,485084,484647,484210,
	483773,483336,482900,482465,482029,481595,481160,480726,
	480292,479859,479426,478994,478562,478130,477699,477268,
	476837,476407,475977,475548,475119,474690,474262,473834,
	473407,472979,472553,472126,471701,471275,470850,470425,
	470001,469577,469153,468730,468307,467884,467462,467041,
	466619,466198,465778,465358,464938,464518,464099,463681,
	463262,462844,462427,462010,461593,461177,460760,460345,
	459930,459515,459100,458686,458272,457859,457446,457033,
	456621,456209,455797,455386,454975,454565,454155,453745,
	453336,452927,452518,452110,451702,451294,450887,450481,
	450074,449668,449262,448857,448452,448048,447644,447240,
	446836,446433,446030,445628,445226,444824,444423,444022,
	443622,443221,442821,442422,442023,441624,441226,440828,
	440430,440033,439636,439239,438843,438447,438051,437656,
	437261,436867,436473,436079,435686,435293,434900,434508,
	434116,433724,433333,432942,432551,432161,431771,431382,
	430992,430604,430215,429827,429439,429052,428665,428278,
	427892,427506,427120,426735,426350,425965,425581,425197,
	424813,424430,424047,423665,423283,422901,422519,422138,
	421757,421377,420997,420617,420237,419858,419479,419101,
	418723,418345,417968,417591,417214,416838,416462,416086,
	415711,415336,414961,414586,414212,413839,413465,413092,
	412720,412347,411975,411604,411232,410862,410491,410121,
	409751,409381,409012,408643,408274,407906,407538,407170,
	406803,406436,406069,405703,405337,404971,404606,404241,
	403876,403512,403148,402784,402421,402058,401695,401333,
	400970,400609,400247,399886,399525,399165,398805,398445,
	398086,397727,397368,397009,396651,396293,395936,395579,
	395222,394865,394509,394153,393798,393442,393087,392733,
	392378,392024,391671,391317,390964,390612,390259,389907,
	389556,389204,388853,388502,388152,387802,387452,387102,
	386753,386404,386056,385707,385359,385012,384664,384317,
	383971,383624,383278,382932,382587,382242,381897,381552,
	381208,380864,380521,380177,379834,379492,379149,378807,
	378466,378124,377783,377442,377102,376762,376422,376082,
	375743,375404,375065,374727,374389,374051,373714,373377,
	373040,372703,372367,372031,371695,371360,371025,370690,
	370356,370022,369688,369355,369021,368688,368356,368023,
	367691,367360,367028,366697,366366,366036,365706,365376,
	365046,364717,364388,364059,363731,363403,363075,362747,
	362420,362093,361766,361440,361114,360788,360463,360137,
	359813,359488,359164,358840,358516,358193,357869,357547,
	357224,356902,356580,356258,355937,355616,355295,354974,
	354654,354334,354014,353695,353376,353057,352739,352420,
	352103,351785,351468,351150,350834,350517,350201,349885,
	349569,349254,348939,348624,348310,347995,347682,347368,
	347055,346741,346429,346116,345804,345492,345180,344869,
	344558,344247,343936,343626,343316,343006,342697,342388,
	342079,341770,341462,341154,340846,340539,340231,339924,
	339618,339311,339005,338700,338394,338089,337784,337479,
	337175,336870,336566,336263,335959,335656,335354,335051,
	334749,334447,334145,333844,333542,333242,332941,332641,
	332341,332041,331741,331442,331143,330844,330546,330247,
	329950,329652,329355,329057,328761,328464,328168,327872,
	327576,327280,326985,326690,326395,326101,325807,325513,
	325219,324926,324633,324340,324047,323755,323463,323171,
	322879,322588,322297,322006,321716,321426,321136,320846,
	320557,320267,319978,319690,319401,319113,318825,318538,
	318250,317963,317676,317390,317103,316817,316532,316246,
	315961,315676,315391,315106,314822,314538,314254,313971,
	313688,313405,313122,312839,312557,312275,311994,311712,
	311431,311150,310869,310589,310309,310029,309749,309470,
	309190,308911,308633,308354,308076,307798,307521,307243,
	306966,306689,306412,306136,305860,305584,305308,305033,
	304758,304483,304208,303934,303659,303385,303112,302838,
	302565,302292,302019,301747,301475,301203,300931,300660,
	300388,300117,299847,299576,299306,299036,298766,298497,
	298227,297958,297689,297421,297153,296884,296617,296349,
	296082,295815,295548,295281,295015,294749,294483,294217,
	293952,293686,293421,293157,292892,292628,292364,292100,
	291837,291574,291311,291048,290785,290523,290261,289999,
	289737,289476,289215,288954,288693,288433,288173,287913,
	287653,287393,287134,286875,286616,286358,286099,285841,
	285583,285326,285068,284811,284554,284298,284041,283785,
	283529,283273,283017,282762,282507,282252,281998,281743,
	281489,281235,280981,280728,280475,280222,279969,279716,
	279464,279212,278960,278708,278457,278206,277955,277704,
	277453,277203,276953,276703,276453,276204,275955,275706,
	275457,275209,274960,274712,274465,274217,273970,273722,
	273476,273229,272982,272736,272490,272244,271999,271753,
	271508,271263,271018,270774,270530,270286,270042,269798,
	269555,269312,269069,268826,268583,268341,268099,267857
};


// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CModule()
{
	m_Loaded = false;
	m_Playing = false;
	m_PeriodScale = -1;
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
		m_Channels[i].Init(this, pChannels + i);
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::Prepare()
{
	// Kill invalid notes/instruments
	for (int i = 0; i < m_Patterns.Length(); i++)
	{
		for (int j = 0; j < m_Patterns[i].m_Notes.Length(); j++)
		{
			// If there is an instrument number
			if (m_Patterns[i].m_Notes[j].m_iInstrument != -1)
			{
				int Note = m_Patterns[i].m_Notes[j].m_Note;
				int iInstrument = m_Patterns[i].m_Notes[j].m_iInstrument;
				const CInstrument &Instrument = m_Instruments[m_Patterns[i].m_Notes[j].m_iInstrument];

				// If there is an invalid instrument number or invalid instrument
				if (!m_Instruments.IsValidIndex(iInstrument) || !Instrument.m_Valid)
				{
					CLog::Write("DEBUG: killed invalid instrument number\n");
					m_Patterns[i].m_Notes[j].m_Note = -1;
					m_Patterns[i].m_Notes[j].m_iInstrument = -1;
				}

				// If there is a note number
				else if (Note != -1)
				{
					if (!Instrument.m_Samples.IsValidIndex(Instrument.m_SampleTable[Note]) ||
						!Instrument.m_Samples[Instrument.m_SampleTable[Note]]->m_Valid)
					{
						CLog::Write("DEBUG: killed dead note\n");
						m_Patterns[i].m_Notes[j].m_Note = -1;
						m_Patterns[i].m_Notes[j].m_Effect = -1;
					}
				}
			}
		}
	}

	// Free invalid samples
	for (int i = 0; i < m_Instruments.Length(); i++)
		if (!m_Instruments[i].m_Valid)
			m_Instruments[i].m_Samples.DeleteAndClear();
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
		SetBPM(m_InitialBPM);

		m_Speed = m_InitialSpeed;;
		m_GlobalVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_CurrentPattern = m_PatternOrders[0];
		m_PatternCounter = 0;
		m_PatternDelay = 0;

		for (int i = 0; i < m_Channels.Length(); i++)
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

	for (int i = 0; i < m_Channels.Length(); i++)
		m_Channels[i].StopSample();
}

#define OCTAVE 12
#define HIGH_OCTAVE 2

// ----------------------------------------------------------------
// Name:		ComputePeriod
// Description: None
// ----------------------------------------------------------------
int CModule::ComputePeriod(int Note, int FineTune)
{
	if (m_PeriodScale == EPeriodScale_Amiga)
		return AmigaPeriodTable[FineTune][Note];
	else
		//return 10*12*16*4 - Note*16*4 - FineTune/2;
		return 7680 - (Note << 6) - (FineTune >> 1);
		//return ((20L+2*HIGH_OCTAVE)*OCTAVE+2-Note)*32L-(FineTune>>1);;
}

// ----------------------------------------------------------------
// Name:		ComputeFrequency
// Description: None 
// ----------------------------------------------------------------
int CModule::ComputeFrequency(int Period)
{
	if (m_PeriodScale == EPeriodScale_Amiga)
		return int(NTSC / Period);
	else
	{
		/*
		int32 Shift = Period / 768 - HIGH_OCTAVE;

		if (Shift >= 0)
			return LinearFrequencyTable[Period % 768] >> Shift;
		else
			return LinearFrequencyTable[Period % 768] << (-Shift);
		*/

		return int(8363.0f * NFoo::pow(2.0f, fp32(6*12*16*4 - Period) / fp32(12*16*4))); // FIXME: use table;
	}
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

	for (int i = 0; i < m_Channels.Length(); i++)
	{
		m_Channels[i].m_PatternRepeatCount = -1;
		m_Channels[i].m_PatternRepeatStart = -1;
	}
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

		int16 Period = 0;
		uint8 EffectParam0 = Note.m_EffectParam >> 4;
		uint8 EffectParam1 = Note.m_EffectParam & 0xF;

		// Assign current note effect to the channel
		rChannel.m_Effect = Note.m_Effect;
		rChannel.m_EffectParam = Note.m_EffectParam;
		rChannel.m_VolumeAdd = 0;
		rChannel.m_PeriodAdd = 0;

		// Update channel instrument
		if (Note.m_iInstrument != -1)
			rChannel.m_pInstrument = &m_Instruments[Note.m_iInstrument];

		// Update channel note
		if (Note.m_Note != -1 && Note.m_Note != ENote_KeyOff && rChannel.m_pInstrument)
		{
			// What sample is used to play this note on this instrument
			rChannel.m_pSample = rChannel.m_pInstrument->GetSampleForNote(Note.m_Note);
			rChannel.ResetNote();

			int RealNote = Note.m_Note + rChannel.m_pSample->m_RelativeNote;

			// Calculate period value from note number and finetune
			Period = ComputePeriod(RealNote, rChannel.m_pSample->m_FineTune);

			if (Note.m_Effect != EEffect_SlideTo && Note.m_Effect != EEffect_VolumeSlide_SlideTo)
			{
				rChannel.m_Note = RealNote;
				rChannel.SetPeriod(Period);
				rChannel.SetSample(rChannel.m_pSample);

				if (Note.m_Effect != EEffect_NoteDelay)
					rChannel.TriggSample();
			}
		}

		// Reset instrument
		if (Note.m_iInstrument != -1)
			rChannel.ResetInstrument();

		// Key Off
		if (Note.m_Note == ENote_KeyOff)
			rChannel.OnKeyOff();

		// Envelopes
		rChannel.ProcessEnvelopes();

		// Volume column
		if (Note.m_Volume > 0)
			rChannel.ProcessVolumeColumn(Note.m_Volume);

		// Update "tick 0" effects and init "tick >0" effects
		switch (Note.m_Effect)
		{
			case EEffect_SlideUp:
				rChannel.InitSlide(-Note.m_EffectParam);
				break;

			case EEffect_SlideDown:
				rChannel.InitSlide(Note.m_EffectParam);
				break;

			case EEffect_SlideTo:
				rChannel.InitSlideTo(Period, Note.m_EffectParam);
				break;

			case EEffect_VolumeSlide:
			case EEffect_VolumeSlide_Vibrato:
			case EEffect_VolumeSlide_SlideTo:
			{
				int UpSpeed = Note.EffectParam0();
				int DownSpeed = Note.EffectParam1();
				
				if (UpSpeed && DownSpeed)
					rChannel.m_Effect = -1; // Disable effect
				else if (UpSpeed)
					rChannel.InitVolumeSlide(UpSpeed);
				else
					rChannel.InitVolumeSlide(-DownSpeed);
				break;
			}

			case EEffect_FineSlideUp:
			{
				rChannel.DoFineSlide(-EffectParam1);
				break;
			}

			case EEffect_FineSlideDown:
			{
				rChannel.DoFineSlide(EffectParam1);
				break;
			}

			case EEffect_FineVolumeSlideUp:
			{
				rChannel.DoFineVolumeSlide(EffectParam1);
				break;
			}

			case EEffect_FineVolumeSlideDown:
			{
				rChannel.DoFineVolumeSlide(-EffectParam1);
				break;
			}

			case EEffect_Vibrato:
			case EEffect_Tremolo:
				rChannel.InitVibrato(EffectParam0, EffectParam1);
				break;

			case EEffect_SampleOffset:
				rChannel.DoSampleOffset(int(Note.m_EffectParam) << 8);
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

			case EEffect_SetFineTune:
				if (Note.m_iInstrument != -1)
					rChannel.m_pSample->m_FineTune = Note.m_EffectParam;

				break;

			case EEffect_SetPan:
				rChannel.SetPan(Note.m_EffectParam);
				break;

			case EEffect_SetVolume:
				rChannel.SetVolume(Clamp(Note.m_EffectParam, 0, 64));
				break;

			case EEffect_SetGlobalVolume:
				for (int k = 0; k < m_Channels.Length(); k++)
					m_Channels[k].ReportChange(EChange_Volume);

				m_GlobalVolume = Clamp(Note.m_EffectParam, 0, 64);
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
			{
				int Res;
				if ((Res = rChannel.DoPatternRepeat()) != -1)
				{
					PostEffect = EEffect_PatternRepeat;
					PostEffectParam = Res;
				}

				break;
			}

			case EEffect_KeyOff:
				rChannel.OnKeyOff();
				break;
		}

		rChannel.ApplyChanges();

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
			m_CurrentRow = PostEffectParam;
			break;
	}

	// End of pattern?
	if (m_Playing && m_CurrentRow >= m_Patterns[m_CurrentPattern].m_Length)
		NextPattern();
}

// ----------------------------------------------------------------
// Name:		ProcessEffects
// Description: None
// ----------------------------------------------------------------
void CModule::ProcessEffects()
{
	for (int i = 0; i < m_Channels.Length(); i++)
	{
		m_Channels[i].ProcessEnvelopes();
		m_Channels[i].ProcessEffect(m_Tick);
	}
}
