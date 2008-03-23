// ----------------------------------------------------------------
// File: internal.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/array.h>
#include <framework/base/fixedarray.h>
#include "audiokit.h"

namespace NFramework { namespace NAudioKit
{
	class CMusicPlayer;
	class CMixerEffect;
	class CMixerChunk;

	extern uint8					g_MixVolume;
	extern TFixedArray<int32>		g_MixBuffer;
	extern TArray<CMixerChunk*>		g_MixerChunks;
	extern CStreamFormat			g_StreamFormat;
	extern CMusicPlayer*			g_pMusicPlayer;
#ifdef ENABLE_DSP_EFFECTS
	extern CMixerEffect*			g_pGlobalPostEffect;
#endif
} }
