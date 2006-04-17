// ----------------------------------------------------------------
// File: module.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_MODULE
#define FRAMEWORK_AUDIO_MODULE

#include <foo/func/classregistry.h>
#include <framework/func/string.h>
#include <framework/func/staticvector.h>
#include <framework/audio/audiokit.h>

namespace NFoo
{
	class CMime;
	class CInputStream;
	class COutputStream;
}

namespace NFramework
{
	class CMixerVoice;

	//
	// Optional Module Information
	//
	class CModuleInfo
	{
	public:
		CString		m_Name;
		const char*	m_pType;
		int32		m_NumChannels;
		int32		m_NumInstruments;
	};

	//
	// Module Player
	//
	class CModule : public CMusicModule
	{
	public:
		enum
		{
			ENote_KeyOff				= 0x100,
			ENote_Cut,

			// Effect column
			EEffect_Arpeggio			= 0,
			EEffect_PortaNote,
			EEffect_PortaUp,
			EEffect_PortaDown,
			EEffect_FinePortaUp,
			EEffect_FinePortaDown,
			EEffect_ExtraFinePortaUp,
			EEffect_ExtraFinePortaDown,
			EEffect_VolumeSlide,
			EEffect_VolumeSlide_PortaNote,
			EEffect_VolumeSlide_Vibrato,
			EEffect_FineVolumeSlideUp,
			EEffect_FineVolumeSlideDown,
			EEffect_PanSlide,
			EEffect_Vibrato,
			EEffect_FineVibrato,
			EEffect_Tremolo,
			EEffect_SampleOffset,
			EEffect_PatternJump,
			EEffect_PatternBreak,
			EEffect_PatternDelay,
			EEffect_PatternRepeat,
			EEffect_SetSpeed,
			EEffect_SetTempo,
			EEffect_SetFineTune,
			EEffect_SetPan,
			EEffect_SetVolume,
			EEffect_SetGlobalVolume,
			EEffect_SetEnvelopePosition,
			EEffect_GlobalVolumeSlide,
			EEffect_Retrig,
			EEffect_MultiRetrig,
			EEffect_NoteDelay,
			EEffect_NoteDelay_Attempt,
			EEffect_NoteCut,
			EEffect_KeyOff,

			// Volume column effects (XM only)
			EExtEffect_SetVolume		= 0,
			EExtEffect_SetPan,
			EExtEffect_VolumeSlideUp,
			EExtEffect_VolumeSlideDown,
			EExtEffect_FineVolumeSlideUp,
			EExtEffect_FineVolumeSlideDown,
			EExtEffect_PanSlideLeft,
			EExtEffect_PanSlideRight,
			EExtEffect_SetVibratoSpeed,
			EExtEffect_Vibrato,
			EExtEffect_PortaNote,

			// Instrument envelopes (XM only)
			EEnvelope_On				= 1,
			EEnvelope_Sustain			= 2,
			EEnvelope_Loop				= 4,

			EChange_Period				= 1,
			EChange_Volume				= 2,
			EChange_Pan					= 4,

			EPeriodScale_Amiga			= 0,
			EPeriodScale_Linear,
			
			EMode_ProTracker			= 0,
			EMode_FastTracker,
			EMode_ScreamTracker,

			EFlag_S3M_Slides			= 1,
			EFlag_S3M_ZeroVolOpts		= 2
		};

		//
		class CCommand;

		//
		// Note
		//
		class CNote
		{
		public:
			CNote() : m_Note(-1), m_iInstrument(-1), m_Effect(-1), m_ExtEffect(-1) { }

			uint8						GetEffectParam()	const { return m_EffectParam; }
			uint8						GetEffectParam0()	const { return m_EffectParam >> 4; }
			uint8						GetEffectParam1()	const { return m_EffectParam & 0xF; }

			int16						m_Note;
			int16						m_iInstrument;
			int8						m_Effect;
			uint8						m_EffectParam;
			int8						m_ExtEffect;
			uint8						m_ExtEffectParam;
		};

		//
		// Pattern
		//
		class CPattern
		{
		public:
			TStaticVector<CNote>		m_Notes;
			uint8						m_Length;
		};

		//
		// 16-bit Sample
		//
		class CSample
		{
		public:
			CSample();
			~CSample();

			void						Prepare();

			bool						m_Valid;
			int8						m_RelativeNote;
			int32						m_FineTune;			// Value depends on mod type
			uint8						m_Pan;				// 0 - 255
			uint8						m_Volume;			// 0 - 64
			uint8						m_PlayMode;			// Normal, Loop, Ping-Pong Loop
			int32						m_LoopStart;
			int32						m_LoopEnd;
			uint32						m_DataLength;
			int16*						m_pData;
		};

		//
		// Instrument
		//
		class CInstrument
		{
		public:
			CInstrument();
			~CInstrument();

			int							ProcessVibrato(uint16 &, uint16 &);
			int							ProcessVolumeEnvelope(uint16 &, bool);
			int							ProcessPanningEnvelope(uint16 &, bool);
			CSample*					GetSampleForNote(int Note) { return m_Samples[m_SampleTable[Note]]; }

			bool						HasEnvelopes() const { return m_VolEnvelopeType > 0; }

			//
			bool						m_Valid;

			// Samples
			uint8						m_SampleTable[96];
			TStaticVector<CSample*>		m_Samples;

			// Envelopes
			uint8						m_VolEnvelopeType;
			TStaticVector<uint8>		m_VolEnvelopeTable;
			uint16						m_VolSustainPoint;
			uint16						m_VolLoopStart;
			uint16						m_VolLoopEnd;

			uint8						m_PanEnvelopeType;
			TStaticVector<uint8>		m_PanEnvelopeTable;
			uint16						m_PanSustainPoint;
			uint16						m_PanLoopStart;
			uint16						m_PanLoopEnd;

			// Fade Out
			uint16						m_FadeOut;

			// Vibrato
			uint8						m_VibType;
			uint8						m_VibSweep;
			uint8						m_VibDepth;
			uint8						m_VibRate;
		};

		//
		// Channel
		//
		class CChannel
		{
		public:
			void						Init(CModule *pModule, CMixerVoice *pVoice);
			void						Prepare();

			void						ApplyChanges();
			void						ReportChange(int b) { m_Changes |= b; }

			void						StopSample();
			void						SetPeriod(int);
			void						SetPeriodAdd(int);
			void						SetVolume(int);
			void						SetVolumeAdd(int);
			void						SetPan(int);
			void						SetCommand(int i, CCommand *);

			void						ProcessNote(const CNote &);
			void						ProcessEffects();
			void						ProcessInstrument();

			void						ResetTick();
			void						ResetPatternRepeat();

		private:
			void						ResetNote();			// When note number
			void						ResetInstrument();		// When instrument number
			void						TriggSample();			//
			void						SetSample(CSample *);	// Assign sample parameters to channel
			int16						PlayNote();

			// Effects
			// FIXME: should be independent classes for easy maintenance
			void						InitArpeggio(int Notes);
			void						InitPorta(int Speed);
			void						InitPortaNote(int Period, int Speed);
			void						InitVolumeSlide(int Speed, bool RememberLast);
			void						InitPanSlide(int Speed);
			void						InitGlobalVolumeSlide(int Speed);
			void						InitVibrato(int Speed, int Depth);
			void						InitFineVibrato(int Speed, int Depth);
			void						InitTremolo(int Speed, int Depth);
			void						InitMultiRetrigNote(int Rate, int Vol);
			void						DoArpeggio();
			void						DoPorta();
			void						DoPortaNote();
			void						DoFinePorta(int);
			void						DoExtraFinePorta(int);
			void						DoVolumeSlide();
			void						DoPanSlide();
			void						DoGlobalVolumeSlide();
			void						DoFineVolumeSlide(int);
			void						DoVibrato();
			void						DoFineVibrato();
			void						DoTremolo();
			void						DoSampleOffset(int _SampleOffset);
			void						DoRetrig();
			void						DoMultiRetrig();
			void						DoNoteCut();
			void						DoNoteDelay();
			int							DoPatternRepeat();

			int							ComputePeriod(int Note, int FineTune);
			int							ComputeFrequency(int Period);

			//
			CModule*					m_pModule;				// Pointer to module
			CMixerVoice*				m_pMixerVoice;			// Pointer to a internal channel
			uint8						m_Changes;				// Changes made in a tick (period, volume, pan)

			CNote						m_Note;					// Current note
			int16						m_iInstrument;			// Last instrument number
			int16						m_NoteNumber;			// Last played note number
			CInstrument*				m_pActiveInstrument;	// Active instrument
			CSample*					m_pActiveSample;		// Active sample
			int16						m_Period;				// Current channel period
			int8						m_Volume;				// Current channel volume (0 - 64)
			uint8						m_Pan;					// Current channel pan (0 - 255)

			uint16						m_FadeOutVolume;		// 0x0 - 0x8000
			int8						m_VolumeAdd;			// Used by tremolo
			int16						m_PeriodAdd;			// Used by vibrato

			// Commands
			CCommand*					m_pCommands[256];

			// Remember Effect parameters
			uint8						m_ArgeggioNotes;
			int16						m_PortaSpeed;
			int16						m_PortaNote;
			int16						m_PortaNoteSpeed;
			int8						m_FinePortaSpeed;
			int8						m_ExtraFinePortaSpeed;
			int16						m_VolumeSlideSpeed;
			int8						m_FineVolumeSlideSpeed;
			int16						m_PanSlideSpeed;
			int16						m_GlobalVolumeSlideSpeed;
			uint8						m_VibratoSpeed;
			uint8						m_VibratoDepth;
			uint8						m_VibratoPosition;
			uint8						m_TremoloSpeed;
			uint8						m_TremoloDepth;
			uint8						m_TremoloPosition;
			int32						m_SampleOffset;
			uint8						m_Retrig;
			uint8						m_MultiRetrigRate;
			uint8						m_MultiRetrigVol;
			int16						m_PatternRepeatStart;
			int16						m_PatternRepeatCount;

			// S3M
			uint8						m_S3M_ZeroVolOpts;

			// Instrument Envelope & Vibrato
			bool						m_KeyOff;
			uint8						m_EnvelopeVolume;
			int8						m_EnvelopePanning;
			uint16						m_InstVolEnvelopePosition;
			uint16						m_InstPanEnvelopePosition;
			uint16						m_InstVibPosition;
			uint16						m_InstVibSweepPosition;
		};

		//
		// Command
		//
		class CCommand
		{
		public:
			virtual void				Init(CChannel &, const CNote &) pure;
			virtual void				Update(CChannel &, const CNote &) pure;
		};

		friend class					CChannel;

		CModule();
		~CModule();

		bool							Load(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads any supported format
		bool							LoadMOD(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .mod module
		bool							LoadMTM(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .mtm module
		bool							LoadS3M(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .s3m module
		bool							LoadXM(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .xm module

		void							Start();											// Start playing
		void							Stop();												// Stop playing
		void							NextPattern();										// Jump to next pattern
		void							Player();											// Player code

		bool							IsReady()											const	{ return m_Ready; }
		bool							IsPlaying()											const	{ return m_Playing; }
		int								GetBPM()											const	{ return m_BPM; }
		int								GetCurrentRow()										const	{ return m_CurrentRow; }
		int								GetCurrentPattern()									const	{ return m_CurrentPattern; }
		int								GetSongPositon()									const	{ return m_SongPosition; }
		int								GetSongLength()										const	{ return m_PatternOrders.GetLength(); }

		void							SetMasterVolume(uint8 Volume)								{ m_MasterVolume = Volume; }

		template <typename T>
		void AllocChannelCommand(int)
		{
			for (int i = 0; i < m_Channels.GetLength(); i++)
				m_Channels[i].SetCommand(new T);
		}

	private:
		void							Prepare();
		void							SetBPM(int);
		void							AllocateChannels(int);
		void							ProcessRow();
		void							ProcessTick();
		void							ProcessInstrument();

		//
		bool							m_Ready;
        bool							m_Playing;
		TStaticVector<CInstrument>		m_Instruments;
		TStaticVector<CPattern>			m_Patterns;
		TStaticVector<CChannel>			m_Channels;
		TVector<uint8>					m_PatternOrders;

		uint8							m_MasterVolume;		// 0 - 64

		// Tracker specializations
		int8							m_Mode;				// Tracker Emulate Mode
		int8							m_PeriodScale;		// Linear, Amiga
		uint8							m_Flags;

        // Song
		uint8							m_InitialSpeed;		// Initial Speed
		uint8							m_InitialBPM;		// Initial BPM
        uint8							m_Speed;			// Song Speed
        uint16							m_BPM;				// Tempo
        uint8							m_Tick;				// Current Tick
		uint8							m_GlobalVolume;		// 0 - 64
		int16							m_CurrentRow;		// Pattern Row
		int16							m_CurrentPattern;	// Current Pattern
		int16							m_SongPosition;		// Current Position in m_PatternOrders

        // Effects
		int8							m_PostEffect;
		uint16							m_PostEffectParam;
		uint8							m_PatternDelay;		// Current Pattern Delay        

		// Internal
		CMixerChunk*		m_pMixerVoices;
	};

	//
	// Module Format (.mod, .xm)
	//
	class CModuleFormat : public NFoo::NClassRegistry::CClass
	{
	public:
		virtual bool CanHandle(const NFoo::CMime &)													pure;
		virtual bool Load(NFoo::CInputStream &, CModule &, CModuleInfo *)							{ return false; }
		virtual bool Write(NFoo::COutputStream &, const CModule &)									{ return false; }
	};
}

#endif
