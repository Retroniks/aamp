// ----------------------------------------------------------------
// File: dsp.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SOUND_DSP
#define FRAMEWORK_SOUND_DSP

#include <foo/base/base.h>

namespace NFramework
{
	//
	// Effect
	//
	class IMixerEffect
	{
	public:
		virtual ~IMixerEffect() { }
		virtual void Reset() pure;
		virtual void Process(int32 Input, int32 &rOutput) pure;
		virtual void Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput) pure;
		virtual bool IsDone(int Position, int Length) pure;
	};

	//
	// All Pass Filter
	//
	class CAllPassFilter// : public IMixerEffect
	{
	public:
		CAllPassFilter();
		~CAllPassFilter();

		void	AllocateBuffers(fp32 ms);

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);

		void	SetFeedback(fp32 Feedback) { m_Feedback = int32(256 * Feedback); }

	private:
		int32	m_Feedback;

		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffers[2];
	};

	//
	// Comb Filter
	//
	class CCombFilter// : public IMixerEffect
	{
	public:
		CCombFilter();
		~CCombFilter();

		void	AllocateBuffers(fp32 ms);

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);

//		void	SetDamp(fp32 Damp) { m_Damp = int32(256 * Damp); }
		void	SetFeedback(fp32 Feedback) { m_Feedback = int32(256 * Feedback); }

	private:
		int32	m_Feedback;

		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffers[2];
	};

	//
	// Low-Pass Filter
	//
	class CLowPassFilter : public IMixerEffect
	{
	public:
		CLowPassFilter(int32 Freq);
		~CLowPassFilter();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length);

		void	SetCutOffFrequency(int32);

	private:
		int32	m_PrevL;
		int32	m_PrevR;

		fp32	m_A, m_B;
	};

	//
	// Reverb
	//
	class CReverb : public IMixerEffect
	{
		enum
		{
			NumCombs = 8,
			NumAllPasses = 4
		};

	public:
		CReverb();
		~CReverb();

		void			Reset();
		void			Process(int32 Input, int32 &rOutput);
		void			Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool			IsDone(int Position, int Length);

		void			SetDry(fp32);
		void			SetWet(fp32);
		void			SetDamp(fp32);
		void			SetWidth(fp32);
		void			SetRoomSize(fp32);

	private:
		void			Update();

		fp32			m_Gain;
		fp32			m_Width;
		fp32			m_Dry;
		fp32			m_Wet, m_Wet0, m_Wet1;
		fp32			m_Damp;
		fp32			m_RoomSize;

		CCombFilter		m_CombFilters[NumCombs];
		CAllPassFilter	m_AllPassFilters[NumAllPasses];
	};

	//
	// Delay
	//
	class CDelay : public IMixerEffect
	{
	public:
		CDelay(int ms);
		~CDelay();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length);

		void	SetDelayMix(fp32 DelayMix)	{ m_DelayMix = uint8(256 * DelayMix); }
		void	SetFeedback(fp32 Feedback)	{ m_Feedback = uint8(256 * Feedback); }

	private:
		uint8	m_DelayMix;
		uint8	m_Feedback;

		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffers[2];
	};
}

#endif
