// ----------------------------------------------------------------
// File: dsp_limiter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_limiter.h"

// ----------------------------------------------------------------
// Function:	FMixerDSP_Limiter
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_Limiter::FMixerDSP_Limiter(fp32 ThresholddB, fp32 ReleaseTime)
{
	m_Threshold = FAudioUtil::ConvertdB2Linear(ThresholddB);
	m_ReleaseTime = ReleaseTime;
	m_EnvelopeState = m_Threshold;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Reset(const FAudioMixInfo& Context)
{
	m_ReleaseEnvelope.Initialize(Context.m_SampleRate, m_ReleaseTime);
}

// ----------------------------------------------------------------
// Function:	Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::Process(const FAudioMixInfo& Context)
{
	//if (Context.m_nChannels == 6)
	//{
	//	// 5.1 specialization
	//	ProcessInterleaved6(bufferIn, bufferOut, numSamples);
	//}
	//else if (numChannels == 8)
	//{
	//	// 7.1 specialization
	//	ProcessInterleaved8(bufferIn, bufferOut, numSamples);
	//}
	//else
	{
		ProcessAny(Context.m_pBuffer, Context.m_nSamples, Context.m_nChannels);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessAny
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Limiter::ProcessAny(fp32* pBuffer, int NumSamples, int NumChannels)
{
	fp32 LinkedLevel;
	fp32 GainReduction;

	for (int i = 0; i < NumSamples; i += NumChannels) {
		LinkedLevel = 0.0f;

		for (int c = 0; c < NumChannels; c++)
			LinkedLevel = FMax(LinkedLevel, FMath::Abs(pBuffer[i + c]));

		GainReduction = RunEnvelopes(LinkedLevel);

		if (GainReduction < 1.0f)
		{
			for (int c = 0; c < NumChannels; c++)
				pBuffer[i + c] *= GainReduction;
		}
	}

	m_LastLevel = LinkedLevel;
	m_LastGainReduction = GainReduction;
}

/*
void mgDynamicRangeLimiter::ProcessInterleaved6( const fp32* bufferIn, fp32* bufferOut, int numSamples ) {
	BeginProfileNamedEvent(~0U, __FUNCTION__);

	if ( bufferIn != bufferOut ) {
		ZeroCacheLineRange( bufferOut, numSamples * sizeof( fp32 ) );
	}

	v128 envelopeState_v128 = VLdScalarf( envelopeState );
	v128 gainReduction_v128 = VZerof();
	v128 linkedLevel_v128 = VZerof();

	// process in blocks of 4 frames or 24 fp32s
	int i;
	for ( i = 0; i < numSamples - 23; i += 24 ) {
		if ( CACHE_LINE_SIZE > 0 ) {
			Prefetch( bufferIn, ((4*i) & ~(CACHE_LINE_SIZE-1)) + CACHE_LINE_SIZE );
		}

		v128 bufferIn0 = VLd( bufferIn + i      );
		v128 bufferIn1 = VLd( bufferIn + i + 4  );
		v128 bufferIn2 = VLd( bufferIn + i + 8  );
		v128 bufferIn3 = VLd( bufferIn + i + 12 );
		v128 bufferIn4 = VLd( bufferIn + i + 16 );
		v128 bufferIn5 = VLd( bufferIn + i + 20 );

		v128 frame0000 = VAbsf( bufferIn0 );
		v128 frame0011 = VAbsf( bufferIn1 );
		v128 frame1111 = VAbsf( bufferIn2 );
		v128 frame2222 = VAbsf( bufferIn3 );
		v128 frame2233 = VAbsf( bufferIn4 );
		v128 frame3333 = VAbsf( bufferIn5 );

		v128 temp0 = VMaxf( frame0000, (VShuf<2,3,0,1>( frame0000 )) );
		v128 temp1 = VMaxf( frame1111, (VShuf<2,3,0,1>( frame1111 )) );
		v128 temp2 = VMaxf( frame2222, (VShuf<2,3,0,1>( frame2222 )) );
		v128 temp3 = VMaxf( frame3333, (VShuf<2,3,0,1>( frame3333 )) );

		temp0 = VMrgL( temp0, temp1 );
		temp2 = VMrgL( temp2, temp3 );
		temp0 = VMaxf( temp0, frame0011 );
		temp2 = VMaxf( temp2, frame2233 );
		temp0 = VMaxf( temp0, (VShuf<1,0,3,2>( temp0 )) );
		temp2 = VMaxf( temp2, (VShuf<1,0,3,2>( temp2 )) );

		linkedLevel_v128 = VMrgL( (VShuf<0,2,0,2>( temp0 )), (VShuf<0,2,0,2>( temp2 )) );
		gainReduction_v128 = RunEnvelopes( linkedLevel_v128, envelopeState_v128 );

		v128 gainReduction_v128_xxxx = VSplatX( gainReduction_v128 );
		v128 gainReduction_v128_yyyy = VSplatY( gainReduction_v128 );
		v128 gainReduction_v128_zzzz = VSplatZ( gainReduction_v128 );
		v128 gainReduction_v128_wwww = VSplatW( gainReduction_v128 );
		v128 gainReduction_v128_xxyy = VMrgL( gainReduction_v128_xxxx, gainReduction_v128_yyyy );
		v128 gainReduction_v128_zzww = VMrgL( gainReduction_v128_zzzz, gainReduction_v128_wwww );

		VSt( VMulf( bufferIn0, gainReduction_v128_xxxx ), bufferOut + i      );
		VSt( VMulf( bufferIn1, gainReduction_v128_xxyy ), bufferOut + i + 4  );
		VSt( VMulf( bufferIn2, gainReduction_v128_yyyy ), bufferOut + i + 8  );
		VSt( VMulf( bufferIn3, gainReduction_v128_zzzz ), bufferOut + i + 12 );
		VSt( VMulf( bufferIn4, gainReduction_v128_zzww ), bufferOut + i + 16 );
		VSt( VMulf( bufferIn5, gainReduction_v128_wwww ), bufferOut + i + 20 );
	}

#ifdef SOUND_DSP_DEBUG
	lastLevel = VExtractf( linkedLevel_v128, 3 );
#endif
	lastGainReduction = VExtractf( gainReduction_v128, 3 );

	// store envelopeState_v128 in envelopeState
	envelopeState = VExtractf( envelopeState_v128, 0 );

	// process remaining samples as scalars
	if ( i < numSamples ) {
		fp32 linkedLevel = 0.0f;
		fp32 gainReduction = 0.0f;

		for ( ; i < numSamples; i += 6 ) {
			fp32 linkedLevel0 = idMath::Max( idMath::Fabs( bufferIn[i+0] ), idMath::Fabs( bufferIn[i+1] ) );
			fp32 linkedLevel1 = idMath::Max( idMath::Fabs( bufferIn[i+2] ), idMath::Fabs( bufferIn[i+3] ) );
			fp32 linkedLevel2 = idMath::Max( idMath::Fabs( bufferIn[i+4] ), idMath::Fabs( bufferIn[i+5] ) );
			fp32 linkedLevel3 = idMath::Max( linkedLevel0, linkedLevel1 );
			linkedLevel = idMath::Max( linkedLevel2, linkedLevel3 );

			gainReduction = RunEnvelopes( linkedLevel );

			for ( int c = 0; c < 6; c++ ) {
				bufferOut[i+c] = bufferIn[i+c] * gainReduction;
			}
		}

#ifdef SOUND_DSP_DEBUG
		lastLevel = linkedLevel;
#endif
		lastGainReduction = gainReduction;
	}

	EndProfileNamedEvent();
}

void mgDynamicRangeLimiter::ProcessInterleaved8( const fp32* bufferIn, fp32* bufferOut, int numSamples ) {
	BeginProfileNamedEvent(~0U, __FUNCTION__);

	if ( bufferIn != bufferOut ) {
		ZeroCacheLineRange( bufferOut, numSamples * sizeof( fp32 ) );
	}

	v128 envelopeState_v128 = VLdScalarf( envelopeState );
	v128 gainReduction_v128 = VZerof();
	v128 linkedLevel_v128 = VZerof();

	// process in blocks of 4 frames or 32 fp32s
	int i;
	for ( i = 0; i < numSamples - 31; i += 32 ) {
		if ( CACHE_LINE_SIZE > 0 ) {
			Prefetch( bufferIn, ((4*i) & ~(CACHE_LINE_SIZE-1)) + CACHE_LINE_SIZE );
		}

		v128 bufferIn0 = VLd( bufferIn + i      );
		v128 bufferIn1 = VLd( bufferIn + i + 4  );
		v128 bufferIn2 = VLd( bufferIn + i + 8  );
		v128 bufferIn3 = VLd( bufferIn + i + 12 );
		v128 bufferIn4 = VLd( bufferIn + i + 16 );
		v128 bufferIn5 = VLd( bufferIn + i + 20 );
		v128 bufferIn6 = VLd( bufferIn + i + 24 );
		v128 bufferIn7 = VLd( bufferIn + i + 28 );

		v128 temp0 = VMaxf( VAbsf( bufferIn0 ), VAbsf( bufferIn1 ) );
		v128 temp1 = VMaxf( VAbsf( bufferIn2 ), VAbsf( bufferIn3 ) );
		v128 temp2 = VMaxf( VAbsf( bufferIn4 ), VAbsf( bufferIn5 ) );
		v128 temp3 = VMaxf( VAbsf( bufferIn6 ), VAbsf( bufferIn7 ) );

		temp0 = VMaxf( temp0, (VShuf<2,3,0,1>( temp0 )) );
		temp1 = VMaxf( temp1, (VShuf<2,3,0,1>( temp1 )) );
		temp2 = VMaxf( temp2, (VShuf<2,3,0,1>( temp2 )) );
		temp3 = VMaxf( temp3, (VShuf<2,3,0,1>( temp3 )) );

		temp0 = VMrgL( temp0, temp1 );
		temp2 = VMrgL( temp2, temp3 );
		temp0 = VMaxf( temp0, (VShuf<1,0,3,2>( temp0 )) );
		temp2 = VMaxf( temp2, (VShuf<1,0,3,2>( temp2 )) );

		linkedLevel_v128 = VMrgL( (VShuf<0,2,0,2>( temp0 )), (VShuf<0,2,0,2>( temp2 )) );
		gainReduction_v128 = RunEnvelopes( linkedLevel_v128, envelopeState_v128 );

		v128 gainReduction_v128_xxxx = VSplatX( gainReduction_v128 );
		v128 gainReduction_v128_yyyy = VSplatY( gainReduction_v128 );
		v128 gainReduction_v128_zzzz = VSplatZ( gainReduction_v128 );
		v128 gainReduction_v128_wwww = VSplatW( gainReduction_v128 );

		VSt( VMulf( bufferIn0, gainReduction_v128_xxxx ), bufferOut + i      );
		VSt( VMulf( bufferIn1, gainReduction_v128_xxxx ), bufferOut + i + 4  );
		VSt( VMulf( bufferIn2, gainReduction_v128_yyyy ), bufferOut + i + 8  );
		VSt( VMulf( bufferIn3, gainReduction_v128_yyyy ), bufferOut + i + 12 );
		VSt( VMulf( bufferIn4, gainReduction_v128_zzzz ), bufferOut + i + 16 );
		VSt( VMulf( bufferIn5, gainReduction_v128_zzzz ), bufferOut + i + 20 );
		VSt( VMulf( bufferIn6, gainReduction_v128_wwww ), bufferOut + i + 24 );
		VSt( VMulf( bufferIn7, gainReduction_v128_wwww ), bufferOut + i + 28 );
	}

#ifdef SOUND_DSP_DEBUG
	lastLevel = VExtractf( linkedLevel_v128, 3 );
#endif
	lastGainReduction = VExtractf( gainReduction_v128, 3 );

	// store envelopeState_v128 in envelopeState
	envelopeState = VExtractf( envelopeState_v128, 0 );

	// process remaining samples as scalars
	if ( i < numSamples ) {
		fp32 linkedLevel = 0.0f;
		fp32 gainReduction = 0.0f;

		for ( ; i < numSamples; i += 8 ) {
			fp32 linkedLevel0 = idMath::Max( idMath::Fabs( bufferIn[i+0] ), idMath::Fabs( bufferIn[i+1] ) );
			fp32 linkedLevel1 = idMath::Max( idMath::Fabs( bufferIn[i+2] ), idMath::Fabs( bufferIn[i+3] ) );
			fp32 linkedLevel2 = idMath::Max( idMath::Fabs( bufferIn[i+4] ), idMath::Fabs( bufferIn[i+5] ) );
			fp32 linkedLevel3 = idMath::Max( idMath::Fabs( bufferIn[i+6] ), idMath::Fabs( bufferIn[i+7] ) );
			fp32 linkedLevel4 = idMath::Max( linkedLevel0, linkedLevel1 );
			fp32 linkedLevel5 = idMath::Max( linkedLevel2, linkedLevel3 );
			linkedLevel = idMath::Max( linkedLevel4, linkedLevel5 );

			gainReduction = RunEnvelopes( linkedLevel );

			for ( int c = 0; c < 8; c++ ) {
				bufferOut[i+c] = bufferIn[i+c] * gainReduction;
			}
		}

#ifdef SOUND_DSP_DEBUG
		lastLevel = linkedLevel;
#endif
		lastGainReduction = gainReduction;
	}

	EndProfileNamedEvent();
}
*/

//////////////////////////////////////////////////////////////////////////

/*
void mgDynamicRangeLimiterApply::ProcessInterleaved( const fp32* bufferIn, fp32* bufferOut, int numFrames, int numChannels ) {
	const fp32 gainReduction = limiter->GetGainReduction();
	const v128 gainReduction_v128 = VLdScalarf( gainReduction );

	int numSamples = numFrames * numChannels;

	while ( numSamples >= 16 ) {
		VSt( VMulf( VLd( bufferIn      ), gainReduction_v128 ), bufferOut      );
		VSt( VMulf( VLd( bufferIn + 4  ), gainReduction_v128 ), bufferOut + 4  );
		VSt( VMulf( VLd( bufferIn + 8  ), gainReduction_v128 ), bufferOut + 8  );
		VSt( VMulf( VLd( bufferIn + 12 ), gainReduction_v128 ), bufferOut + 12 );

		bufferIn += 16;
		bufferOut += 16;
		numSamples -= 16;
	}

	while ( numSamples-- ) {
		*bufferOut++ = *bufferIn++ * gainReduction;
	}
}
*/