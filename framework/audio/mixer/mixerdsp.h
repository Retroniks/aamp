// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mixerdsp.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MIXERDSP
#define FRAMEWORK_MIXERDSP

#include <framework/base/base.h>

namespace NFramework
{
	namespace NAudioKit
	{
		class CAudioDevice;
	
		class CMixerDSP
		{
		public:
			// Old:
			CMixerDSP(CAudioDevice *pAudioDevice) : m_pAudioDevice(pAudioDevice) { }
			virtual ~CMixerDSP() { }
			virtual void Reset() pure;
			virtual void Process(int32 Input, int32 &rOutput) pure;
			virtual void Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR) pure;
			virtual bool IsDone(int Position, int Length) pure;

			// New interface goes here:
			//virtual void Process(int32 *pSamples, int32 nSamples) pure;

		protected:
			CAudioDevice* m_pAudioDevice;
		};
	}
}

#endif
