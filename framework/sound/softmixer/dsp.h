// ----------------------------------------------------------------
// File: dsp.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_DSPEFFECT_
#define _FRAMEWORK_DSPEFFECT_

#include <foo/base/base.h>

namespace NFramework
{
	//
	// Effect
	//
	class IDSPEffect
	{
	public:
		virtual ~IDSPEffect() { }
		virtual bool IsDone(int Position, int Length) pure;
		virtual void Reset() pure;
		virtual void Process(int32 Input, int32 &Output) pure;
		virtual void Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput) pure;
	};

	//
	// All Pass Filter
	//
	class CAllPassFilter : public IDSPEffect
	{
	public:
		CAllPassFilter();
		~CAllPassFilter();

		bool	IsDone(int Position, int Length);
		void	Reset();
		void	Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput);

		void	SetFeedback(int Feedback) { m_Feedback = Feedback; }

	private:
		uint8	m_Feedback;

		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffer;
	};

	//
	// Comb Filter
	//
	class CCombFilter : public IDSPEffect
	{
	public:
		CCombFilter();
		~CCombFilter();

		bool	IsDone(int Position, int Length);
		void	Reset();
		void	Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput);

		void	SetDamp(int);
		void	SetFeedback(int Feedback) { m_Feedback = Feedback; }

	private:
		uint8	m_Damp0;
		uint8	m_Damp1;
		uint8	m_Feedback;

		int32	m_FilterStore;
		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffer;
	};

	//
	// Reverb
	//
	class CReverb : public IDSPEffect
	{
	public:
		CReverb();
		~CReverb();

		bool	IsDone(int Position, int Length);
		void	Reset();
		void	Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput);

	private:
	};

	//
	// Delay
	//
	class CDelay : public IDSPEffect
	{
	public:
		CDelay();
		~CDelay();

		bool	IsDone(int Position, int Length);
		void	Reset();
		void	Process(int32 Input, int32 &Output);
		void	Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput);

	private:
		uint8	m_DelayMix;
		uint8	m_Feedback;

		int32	m_BufferIndex;
		int32	m_BufferSize;
		int32*	m_pBuffers[2];
	};

	//
	// Distortion
	//
	class CDistortion : public IDSPEffect
	{
	public:
		bool	IsDone(int Position, int Length);
		void	Reset();
		void	Process(int32 LInput, int32 RInput, int32 &LOutput, int32 &ROutput);

	private:
	};
}

#endif
