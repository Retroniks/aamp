// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_chorus.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_CHORUS
#define FRAMEWORK_AUDIO_CHORUS

#include <framework/audio/mixer/mixerdsp.h>

namespace NFramework
{	
	namespace NAudioKit
	{
		//
		// Chorus
		//
		class CChorus : public CMixerDSP
		{
		public:
			CChorus(CAudioDevice *, int Delay = 30, int Depth = 5, int Rate = 5000); // In milliseconds
			~CChorus();

			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length) { return true; }

		private:
			// Sweep
			int32	m_BufferDepth;

			uint8*	m_pSinTable;
			int32	m_SinTableIndex;
			int32	m_SinTableLength;
			int32	m_SinStereoSeparation;

			// Buffers
			int32	m_BufferIndex;
			int32	m_BufferSize;
			int32*	m_pBuffers[2];
		};
	}
}

#endif
