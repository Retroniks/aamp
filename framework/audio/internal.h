// ----------------------------------------------------------------
// File: internal.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/vector.h>
#include <framework/base/staticvector.h>
#include "audiokit.h"

namespace NFramework { namespace NAudioKit
{
	class CMusicPlayer;
	class CMixerEffect;
	class CMixerChunk;

	extern uint8					m_MixVolume;
	extern TStaticVector<int32>		m_MixBuffer;
	extern TVector<CMixerChunk*>	m_MixerChunks;
	extern CStreamFormat			m_StreamFormat;
	extern CMusicPlayer*			m_pModule;
#ifdef ENABLE_DSP_EFFECTS
	extern CMixerEffect*			m_pEffect;
#endif
} }
