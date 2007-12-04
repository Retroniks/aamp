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

	extern uint8					g_MixVolume;
	extern TStaticVector<int32>		g_MixBuffer;
	extern TVector<CMixerChunk*>	g_MixerChunks;
	extern CStreamFormat			g_StreamFormat;
	extern CMusicPlayer*			g_pMusicPlayer;
#ifdef ENABLE_DSP_EFFECTS
	extern CMixerEffect*			g_pGlobalPostEffect;
#endif
} }
