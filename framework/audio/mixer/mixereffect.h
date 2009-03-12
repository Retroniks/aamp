// ----------------------------------------------------------------
// File: mixereffect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MIXEREFFECT
#define FRAMEWORK_MIXEREFFECT

#include <framework/base/base.h>

namespace NFramework
{
	namespace NAudioKit
	{
		class CAudioDevice;
	
		class CMixerDSP
		{
		public:
			CMixerDSP(CAudioDevice *pAudioDevice) : m_pAudioDevice(pAudioDevice) { }
			virtual ~CMixerDSP() { }
			virtual void Reset() pure;
			virtual void Process(int32 Input, int32 &rOutput) pure;
			virtual void Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR) pure;
			virtual bool IsDone(int Position, int Length) pure;

		protected:
			CAudioDevice* m_pAudioDevice;
		};
	}
}

#endif
