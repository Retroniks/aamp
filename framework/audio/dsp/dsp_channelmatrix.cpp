// ----------------------------------------------------------------
// File: dsp_channelmatrix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_channelmatrix.h"

// Pass all channels through unchanged
const float32 FMixerDSP_ChannelMatrix::ms_PresetIdentity[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{
	{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
};

// Swap channels 0 (L) and 1 (R), pass rest through
const float32 FMixerDSP_ChannelMatrix::ms_PresetStereoSwap[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{
	{ 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
};

// Mix L and R equally to both output channels
const float32 FMixerDSP_ChannelMatrix::ms_PresetStereoToMono[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
};

// ITU-R BS.775: 5.1 (L, R, C, LFE, RL, RR) to stereo
// L_out = L + (1/sqrt2)*C + (1/sqrt2)*RL
// R_out = R + (1/sqrt2)*C + (1/sqrt2)*RR
// LFE and remaining channels are discarded
const float32 FMixerDSP_ChannelMatrix::ms_Preset51ToStereo[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{	//        L       R       C       LFE     RL      RR      SL      SR
	{ 1.0000f, 0.0000f, 0.7071f, 0.0000f, 0.7071f, 0.0000f, 0.0000f, 0.0000f },	// L_out
	{ 0.0000f, 1.0000f, 0.7071f, 0.0000f, 0.0000f, 0.7071f, 0.0000f, 0.0000f },	// R_out
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f }
};

// ITU-R BS.775: 7.1 (L, R, C, LFE, RL, RR, SL, SR) to stereo
// L_out = L + (1/sqrt2)*C + (1/sqrt2)*RL + (1/sqrt2)*SL
// R_out = R + (1/sqrt2)*C + (1/sqrt2)*RR + (1/sqrt2)*SR
// LFE is discarded
const float32 FMixerDSP_ChannelMatrix::ms_Preset71ToStereo[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{	//        L       R       C       LFE     RL      RR      SL      SR
	{ 1.0000f, 0.0000f, 0.7071f, 0.0000f, 0.7071f, 0.0000f, 0.7071f, 0.0000f },	// L_out
	{ 0.0000f, 1.0000f, 0.7071f, 0.0000f, 0.0000f, 0.7071f, 0.0000f, 0.7071f },	// R_out
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f }
};

// 7.1 to 5.1: fold side channels (SL, SR) into rear (RL, RR), discard sides
// RL_out = RL + (1/sqrt2)*SL
// RR_out = RR + (1/sqrt2)*SR
const float32 FMixerDSP_ChannelMatrix::ms_Preset71To51[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS] =
{	//        L       R       C       LFE     RL      RR      SL      SR
	{ 1.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },	// L_out
	{ 0.0000f, 1.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },	// R_out
	{ 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },	// C_out
	{ 0.0000f, 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },	// LFE_out
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.7071f, 0.0000f },	// RL_out
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.7071f },	// RR_out
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f },
	{ 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f }
};

// ----------------------------------------------------------------
// Function:	TransformBlock
// Description: Multiply a pre-transposed column-major 4x4 block by a vector
// ----------------------------------------------------------------
F_INLINE static v128 TransformBlock(const v128 aBlock[4], const v128 In)
{
	return v128Util::ColumnMajor::Transform(aBlock[0], aBlock[1], aBlock[2], aBlock[3], In);
}

// ----------------------------------------------------------------
// Function:	FMixerDSP_ChannelMatrix
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_ChannelMatrix::FMixerDSP_ChannelMatrix(const LMatrix& Matrix)
{
	ApplyMatrix(Matrix);
}

// ----------------------------------------------------------------
// Function:	ApplyMatrix
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelMatrix::ApplyMatrix(const LMatrix& Matrix)
{
	FMemory::Copy(m_Matrix, Matrix, sizeof(m_Matrix));

	// Precompute column-major 4x4 subblocks by transposing each quadrant of the 8x8 matrix
	for (int OutGroup = 0; OutGroup < 2; OutGroup++)
	{
		for (int InGroup = 0; InGroup < 2; InGroup++)
		{
			const int OutBase = OutGroup * 4;
			const int InBase = InGroup * 4;
			const v128 R0 = v128::Load(m_Matrix[OutBase + 0][InBase + 0], m_Matrix[OutBase + 0][InBase + 1], m_Matrix[OutBase + 0][InBase + 2], m_Matrix[OutBase + 0][InBase + 3]);
			const v128 R1 = v128::Load(m_Matrix[OutBase + 1][InBase + 0], m_Matrix[OutBase + 1][InBase + 1], m_Matrix[OutBase + 1][InBase + 2], m_Matrix[OutBase + 1][InBase + 3]);
			const v128 R2 = v128::Load(m_Matrix[OutBase + 2][InBase + 0], m_Matrix[OutBase + 2][InBase + 1], m_Matrix[OutBase + 2][InBase + 2], m_Matrix[OutBase + 2][InBase + 3]);
			const v128 R3 = v128::Load(m_Matrix[OutBase + 3][InBase + 0], m_Matrix[OutBase + 3][InBase + 1], m_Matrix[OutBase + 3][InBase + 2], m_Matrix[OutBase + 3][InBase + 3]);
			v128Util::Transpose(R0, R1, R2, R3, m_aBlocks[OutGroup][InGroup][0], m_aBlocks[OutGroup][InGroup][1], m_aBlocks[OutGroup][InGroup][2], m_aBlocks[OutGroup][InGroup][3]);
		}
	}

	// Precompute duplicate rows for 2-channel path: [m[i][0], m[i][1], m[i][0], m[i][1]]
	m_aRow2[0] = v128::Load(m_Matrix[0][0], m_Matrix[0][1], m_Matrix[0][0], m_Matrix[0][1]);
	m_aRow2[1] = v128::Load(m_Matrix[1][0], m_Matrix[1][1], m_Matrix[1][0], m_Matrix[1][1]);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelMatrix::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	Process2
// Description:	Stereo: 2 frames per iteration using HAdd + Shuffle
// ----------------------------------------------------------------
static void Process2(float32* pMixBuffer, int nFrames, const v128 aRow2[2])
{
	int iFrame = 0;
	for (; iFrame <= nFrames - 2; iFrame += 2)
	{
		const v128 In = v128::Load(&pMixBuffer[iFrame * 2]);
		const v128 H = v128::HAdd(v128::Mul(In, aRow2[0]), v128::Mul(In, aRow2[1]));
		v128::Store(v128::Shuffle1<0, 2, 1, 3>(H), &pMixBuffer[iFrame * 2]);
	}

	// Scalar tail for odd frame count
	if (iFrame < nFrames)
	{
		const int iSample = iFrame * 2;
		const float32 L = pMixBuffer[iSample + 0];
		const float32 R = pMixBuffer[iSample + 1];
		pMixBuffer[iSample + 0] = v128::Extract<0>(aRow2[0]) * L + v128::Extract<1>(aRow2[0]) * R;
		pMixBuffer[iSample + 1] = v128::Extract<0>(aRow2[1]) * L + v128::Extract<1>(aRow2[1]) * R;
	}
}

// ----------------------------------------------------------------
// Function:	Process8
// Description:	Fully aligned SIMD matrix multiply
// ----------------------------------------------------------------
static void Process8(float32* pMixBuffer, int nFrames, const v128 aBlocks[2][2][4])
{
	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		float32* pFrame = pMixBuffer + iFrame * 8;
		const v128 In0 = v128::Load(&pFrame[0]);
		const v128 In1 = v128::Load(&pFrame[4]);
		v128::Store(v128::Add(TransformBlock(aBlocks[0][0], In0), TransformBlock(aBlocks[0][1], In1)), &pFrame[0]);
		v128::Store(v128::Add(TransformBlock(aBlocks[1][0], In0), TransformBlock(aBlocks[1][1], In1)), &pFrame[4]);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessAny
// Description: N/A
// ----------------------------------------------------------------
static void ProcessAny(float32* pMixBuffer, int nFrames, int nChannels, const float32 aMatrix[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS])
{
	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;

		float32 aIn[F_AUDIO_MAX_CHANNELS];
		for (int c = 0; c < nChannels; c++)
			aIn[c] = pMixBuffer[iSample + c];

		for (int OutCh = 0; OutCh < nChannels; OutCh++)
		{
			float32 Sum = 0.0f;
			for (int InCh = 0; InCh < nChannels; InCh++)
				Sum += aMatrix[OutCh][InCh] * aIn[InCh];
			pMixBuffer[iSample + OutCh] = Sum;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelMatrix::Process(const FAudioMixInfo& Context)
{
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;
	float32* pMixBuffer = Context.m_pBuffer;

	if (nChannels == 2)
		Process2(pMixBuffer, nFrames, m_aRow2);
	else if (nChannels == 8)
		Process8(pMixBuffer, nFrames, m_aBlocks);
	else
		ProcessAny(pMixBuffer, nFrames, nChannels, m_Matrix);
}
