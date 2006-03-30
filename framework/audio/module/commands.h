// ----------------------------------------------------------------
// File: commands.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_MODULE_COMMANDS
#define FRAMEWORK_AUDIO_MODULE_COMMANDS

#include "module.h"
#include "tables.h"

namespace NFramework
{
	//
	// XM Vibrato
	//
	class XM_Vibarto : public CModule::CCommand
	{
	public:
		//
		void Init(CModule::CChannel &Channel, const CModule::CNote &Note)
		{
			int Speed = Note.GetEffectParam0();
			int Depth = Note.GetEffectParam1();

			if (Speed)
				m_VibratoSpeed = Speed;

			if (Depth)
				m_VibratoDepth = Depth << 2;

			Channel.SetPeriodAdd(m_VibratoDepth * SinVibratoTable[m_VibratoPosition] >> 7);
		}

		//
		void Update(CModule::CChannel &Channel, const CModule::CNote &Note)
		{
			Channel.SetPeriodAdd(m_VibratoDepth * SinVibratoTable[m_VibratoPosition] >> 7);
			m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
		}

	private:
		uint8	m_VibratoSpeed;
		uint8	m_VibratoDepth;
		uint8	m_VibratoPosition;
	};
}

#endif
