//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// File: reverb.h
////
//// Copyright (C) Markus Buretorp
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
//#ifndef FRAMEWORK_REVERB
//#define FRAMEWORK_REVERB
//
//#ifdef FIXME
//
//#include <framework/audio/mixer/mixerdsp.h>
//#include "freeverb/revmodel.h"
//
//namespace NFramework
//{
//	namespace NAudioKit
//	{
//		class CAudioDevice;
//	
//		//
//		// All Pass Filter
//		//
//		class CAllPassFilter// : public CMixerEffect
//		{
//		public:
//			CAllPassFilter();
//			~CAllPassFilter();
//
//			void	AllocateBuffers(fp32 ms);
//
//			void	Reset();
//			void	Process(int32 Input, int32 &rOutput);
//			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
//
//			void	SetFeedback(fp32 Feedback) { m_Feedback = int32(256 * Feedback); }
//
//		private:
//			int32	m_Feedback;
//
//			int32	m_BufferIndex;
//			int32	m_BufferSize;
//			int32*	m_pBuffers[2];
//		};
//
//		//
//		// Comb Filter
//		//
//		class CCombFilter// : public CMixerEffect
//		{
//		public:
//			CCombFilter();
//			~CCombFilter();
//
//			void	AllocateBuffers(fp32 ms);
//
//			void	Reset();
//			void	Process(int32 Input, int32 &rOutput);
//			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
//
//			void	SetFeedback(fp32 Feedback) { m_Feedback = int32(256 * Feedback); }
//
//		private:
//			int32	m_Feedback;
//
//			int32	m_BufferIndex;
//			int32	m_BufferSize;
//			int32*	m_pBuffers[2];
//		};
//
//		//
//		// Reverb
//		//
//		class CReverb : public CMixerEffect
//		{
//			enum
//			{
//				NumCombs = 8,
//				NumAllPasses = 4
//			};
//
//		public:
//			CReverb();
//			~CReverb();
//
//			void			Reset();
//			void			Process(int32 Input, int32 &rOutput);
//			void			Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
//			bool			IsDone(int Position, int Length);
//
//			void			SetDry(fp32);
//			void			SetWet(fp32);
//			void			SetDamp(fp32);
//			void			SetWidth(fp32);
//			void			SetRoomSize(fp32);
//
//		private:
//			void			Update();
//
//			fp32			m_Gain;
//			fp32			m_Width;
//			fp32			m_Dry;
//			fp32			m_Wet, m_Wet0, m_Wet1;
//			fp32			m_Damp;
//			fp32			m_RoomSize;
//
//			CCombFilter		m_CombFilters[NumCombs];
//			CAllPassFilter	m_AllPassFilters[NumAllPasses];
//		};
//
//		class CFreeverb : public CMixerEffect
//		{
//		public:
//			CFreeverb();
//
//			void			Reset();
//			void			Process(int32 Input, int32 &rOutput);
//			void			Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
//			bool			IsDone(int Position, int Length);
//
//		private:
//			revmodel freeverb;
//		};
//	}
//}
//
//#endif
//#endif
