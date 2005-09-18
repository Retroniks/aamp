// ----------------------------------------------------------------
// File: soundserver.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_SOUNDSERVER_
#define _FRAMEWORK_SOUNDSERVER_

#include <foo/func/classregistry.h>
#include <framework/func/staticvector.h>
#include "softmixer/mixer.h"

namespace NFramework
{
	class CMixerChannel;

	//
	// MusicModule
	//
	class IMusicModule
	{
	public:
		virtual void 				Start()														pure;
		virtual void 				Player()													pure;
		virtual bool 				IsReady()											const	pure;
		virtual bool 				IsPlaying()											const	pure;
		virtual int  				GetTickFreq() 										const	pure;
	};

	//
	// Sound Source 
	//
	class CSoundSource
	{
	public:
		CSoundSource();

		bool						m_Stereo;
		uint8						m_Volume;
		int8						m_Pan;
		uint32						m_Frequency;
		uint8						m_PlayMode;
		uint32						m_LoopStart;
		uint32						m_LoopEnd;
		int8						m_Channel;

		uint32						m_DataLength;
		const int16*				m_pData[2];
	};

	//
	// Abstract Sound Server
	//
	class ISoundServer : public NFoo::NClassRegistry::CClass
	{
	public:
		enum 
		{
			EPlayMode_Normal	= 0,
			EPlayMode_Loop,
			EPlayMode_PingPong
		};

		//
		// Sound Format
		//
		class CSoundFormat
		{
		public:
			uint8						m_FormatChannels;
			uint32						m_SampleRate;
			uint16						m_BufferSize;
		};

		//
		// Channel Group
		//
		class CChannelGroup
		{
		public:
			int16						GetFreeChannel();
			CMixerChannel*				TriggSound(const CSoundSource &);

			TStaticVector<CMixerChannel> m_Channels;
		};

		ISoundServer() : m_Started(false)															{ ms_pInstance = this; }
		virtual ~ISoundServer()																		{ ms_pInstance = 0x0; }
		
		virtual bool					Start(int SampleRate, int FormatChannels)					pure;
		virtual bool					Halt()														pure;

		virtual CChannelGroup*			AllocateChannelGroup(int16)									pure;
		virtual bool					ReleaseChannelGroup(CChannelGroup *)							pure;
		virtual void					AttachModule(IMusicModule *)								pure;

		virtual void					SetMixerVolume(uint8)										pure;
		virtual fp32					MixerVolume()										const	pure;
		virtual int						ActiveChannels()									const	pure;

		int32							GetBufferSizeForTime(fp32 ms)						const	{ return m_SoundFormat.m_SampleRate * ms / 1000; }
		const CSoundFormat&				SoundFormat()										const	{ return m_SoundFormat; }

		static ISoundServer&			Instance()													{ return *ms_pInstance; }
		static ISoundServer*			Create()													{ return (ISoundServer*)NFoo::NClassRegistry::CreateByTag("framework/soundserver"); }

	protected:
		bool							m_Started;
		CSoundFormat					m_SoundFormat;

	private:
		static ISoundServer*			ms_pInstance;
	};
}

#endif
