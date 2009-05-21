// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_foldbackdistortion.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_FOLDBACKDISTORTION
#define FRAMEWORK_AUDIO_FOLDBACKDISTORTION

#include <framework/audio/mixer/mixerdsp.h>

namespace NFramework
{	
	namespace NAudioKit
	{
		//
		// Simple Distortion
		//
		class CFoldBackDistortion : public CMixerDSP
		{
		public:
			CFoldBackDistortion(CAudioDevice *, int Threshold);

			void	Reset() { }
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length) { return true; }

		private:
			int32	m_Threshold;
		};
	}
}

#endif
