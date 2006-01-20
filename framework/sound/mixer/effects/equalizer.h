// ----------------------------------------------------------------
// File: equalizer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_EQUALIZER
#define FRAMEWORK_EQUALIZER

#include "chamberlinfilter.h"

namespace NFramework
{
	//
	// 10-Band Equalizer
	//
	class CEqualizer  : public IMixerEffect
	{
	public:
		CEqualizer();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length) { return true; }

		void	SetBandLevel(int Index, int Level);

	private:
		int16	m_aBandLevel[10]; // -256 - 256
		CChamberlinFilter m_aBand[10];
	};
}

#endif
