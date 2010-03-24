// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: audiodevice.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIODEVICE
#define FRAMEWORK_AUDIODEVICE

#include <framework/base/array.h>
#include <framework/base/class.h>

namespace NFramework
{
	class CVoice;
	class CVoicePool;
	class CMusicCallback;

	// Audio device format
	enum EAudioDeviceFormat
	{
		AD_FMT_INVALID				= 0,
		AD_FMT_STEREO				= 2,
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMusicCallback
	// Description: Callback for music playback
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMusicCallback
	{
	public:
		virtual					~CMusicCallback() 	{ }
		virtual void			PlayTick() 			pure;
		virtual int				GetBPM() 	const   pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CAudioDevice
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CAudioDevice : public CClass
	{
		F_CLASS_DECLARE(CAudioDevice, CClass);

	public:
		virtual bool				Open(EAudioDeviceFormat Format, int SampleRate) pure;
		virtual bool				Close() pure;

		virtual CVoicePool*		CreateMixerBoard(int NumChannels) pure;
		virtual bool				DestroyMixerBoard(CVoicePool *) pure;

		virtual void				SetMusicCallback(CMusicCallback *) pure;

		virtual EAudioDeviceFormat	GetFormat() const pure;
		virtual int32				GetSampleRate() const pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CAudioDevice_PortAudio
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CAudioDevice_PortAudio : public CAudioDevice
	{
		F_CLASS_DECLARE(CAudioDevice_PortAudio, CAudioDevice);

	public:
								CAudioDevice_PortAudio();
		virtual					~CAudioDevice_PortAudio();

		bool					Open(EAudioDeviceFormat Format, int SampleRate);
		bool					Close();

		CVoicePool*				CreateMixerBoard(int NumChannels);
		bool					DestroyMixerBoard(CVoicePool *);

		void					SetMixVolumeReduction(int Volume)				{ m_MixVolumeReduction = Volume; }
		void					SetMusicCallback(CMusicCallback *);

		EAudioDeviceFormat		GetFormat()								const	{ return m_Format; }
		int32					GetSampleRate()							const	{ return m_SampleRate; }
		int32					GetNumberOfChannels()					const;
		int32					GetNumberOfPlayingVoices()				const;
		int32					GetFramesFromTime(int ms)				const;
		int32					GetFramesFromTime(fp32 ms)				const;

	private:
		friend void				MixerCallback(CAudioDevice *, int16 *pOutput, int Frames);

	private:
		int32					m_SampleRate;
		int32					m_MixVolumeReduction;
		EAudioDeviceFormat		m_Format;

		CMusicCallback*			m_pMusicCallback;
		TArrayPOD<CVoicePool*>	m_Mixers;

		struct SAD_ImplData*	m_pImplData;
	};

	void MixerCallback(CAudioDevice *, int16 *pOutput, int Frames);
}

#endif
