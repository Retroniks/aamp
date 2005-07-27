// ----------------------------------------------------------------
// File: module.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_MODULE_
#define _FRAMEWORK_MODULE_

#include <foo/func/classregistry.h>
#include <framework/func/string.h>
#include <framework/func/staticvector.h>

namespace NFoo
{
	class CMime;
	class CInputStream;
	class COutputStream;
}

namespace NFramework
{
	class CMixerChannel;

	//
	// mod/xm Module
	//
	class CModule
	{
	public:
		enum
		{
			ENote_KeyOff				= 0xFF,

			// Effect column
			EEffect_Arpeggio			= 0,
			EEffect_PortaNote,
			EEffect_PortaUp,
			EEffect_PortaDown,
			EEffect_FineSlideUp,
			EEffect_FineSlideDown,
			EEffect_VolumeSlide,
			EEffect_VolumeSlide_PortaNote,
			EEffect_VolumeSlide_Vibrato,
			EEffect_FineVolumeSlideUp,
			EEffect_FineVolumeSlideDown,
			EEffect_Vibrato,
			EEffect_Tremolo,
			EEffect_SampleOffset,
			EEffect_PatternJump,
			EEffect_PatternBreak,
			EEffect_PatternDelay,
			EEffect_PatternRepeat,
			EEffect_SetSpeed,
			EEffect_SetFineTune,
			EEffect_SetPan,
			EEffect_SetVolume,
			EEffect_SetGlobalVolume,
			EEffect_SetEnvelopePosition,
			EEffect_GlobalVolumeSlide,
			EEffect_Retrig,
			EEffect_MultiRetrig,
			EEffect_NoteDelay,
			EEffect_NoteCut,
			EEffect_KeyOff,

			// Volume column effects (XM only)
			EExtEffect_SetVolume		= 0,
			EExtEffect_SetPan,
			EExtEffect_VolumeSlideUp,
			EExtEffect_VolumeSlideDown,
			EExtEffect_FineVolumeSlideUp,
			EExtEffect_FineVolumeSlideDown,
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
			EMode_FastTracker
		};

		//
		// Note
		//
		class CNote
		{
		public:
			uint8						EffectParam() const { return m_EffectParam; }
			uint8						EffectParam0() const { return m_EffectParam >> 4; }
			uint8						EffectParam1() const { return m_EffectParam & 0xF; }

			int16						m_iInstrument;
			int16						m_Note;
			int8						m_Effect;
			uint8						m_EffectParam;
			int8						m_ExtEffect;
			uint8						m_ExtEffectParam;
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
			int8						m_FineTune;			// Value depends on mod type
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
			CSample*					GetSampleForNote(int _Note) { return m_Samples[m_SampleTable[_Note]]; }

			//
			bool						m_Valid;

			// Samples
			uint8						m_SampleTable[96];
			TStaticVector<CSample*>		m_Samples;

			// Envelope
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

			uint16						m_VolumeFadeOut;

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
			void						Init(CModule *_pModule, CMixerChannel *_pChannel);
			void						Prepare();

			void						ApplyChanges();
			void						ReportChange(int b) { m_Changes |= b; }

			void						StopSample();
			void						SetPeriod(int);
			void						SetVolume(int);
			void						SetPan(int);

			void						ProcessNote(const CNote &, int8 &, uint16 &);
			void						ProcessEffect();
			void						ProcessInstrument();

			void						ResetTick();
			void						ResetPatternRepeat();

		private:
			void						ResetNote();			// When note number
			void						ResetInstrument();		// When instrument number
			void						TriggSample();			// "Key down"
			void						KeyOff();				// "Key up"
			void						SetSample(CSample *);	// Assign sample parameters to channel

			// *** Effects ***
			void						InitPorta(int _Speed);
			void						InitPortaNote(int _Period, int _Speed);
			void						InitVolumeSlide(int _Speed);
			void						InitGlobalVolumeSlide(int _Speed);
			void						InitVibrato(int _Speed, int _Depth);
			void						InitMultiRetrigNote(int _Rate, int _Vol);
			void						DoPorta(int);
			void						DoPortaNote();
			void						DoVolumeSlide();
			void						DoGlobalVolumeSlide();
			void						DoFineSlide(int);
			void						DoFineVolumeSlide(int);
			void						DoVibrato();
			void						DoTremolo();
			void						DoSampleOffset(int _SampleOffset);
			void						DoMultiRetrig();
			int							DoPatternRepeat();

			int							ComputePeriod(int Note, int FineTune);
			int							ComputeFrequency(int Period);

			//
			CModule*					m_pModule;				// Pointer to module
			CMixerChannel*				m_pMixerChannel;		// Pointer to a internal channel
			uint8						m_Changes;				// Changes made in a tick (period, volume, pan)

			CInstrument*				m_pInstrument;			// Last used instrument
			CSample*					m_pSample;				// Last used sample
			uint8						m_Note;					// Last played note
			int16						m_Period;				// Current channel period
			int8						m_Volume;				// Current channel volume
			uint8						m_Pan;					// Current channel pan

			int8						m_Effect;				// Effect column
			uint8						m_EffectParam;			// Effect param
			int8						m_ExtEffect;			// Volume column in .xm
			uint8						m_ExtEffectParam;		// Volume column effect param
			uint16						m_FadeOutVolume;		// 0x0 - 0x8000
			int8						m_VolumeAdd;			// Used by tremolo
			int16						m_PeriodAdd;			// Used by vibrato

			// Remember Effect parameters
			int16						m_PortaSpeed;
			int16						m_PortaNote;
			int16						m_PortaNoteSpeed;
			int16						m_VolumeSlideSpeed;
			int16						m_GlobalVolumeSlideSpeed;
			int8						m_FineSlideSpeed;
			int8						m_FineVolumeSlideSpeed;
			uint8						m_VibratoSpeed;
			uint8						m_VibratoDepth;
			uint8						m_VibratoPosition;
			uint16						m_SampleOffset;
			uint8						m_Retrig;
			uint8						m_MultiRetrigRate;
			uint8						m_MultiRetrigVol;
			int16						m_PatternRepeatStart;
			int16						m_PatternRepeatCount;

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
		// Pattern
		//
		class CPattern
		{
		public:
			TStaticVector<CNote>		m_Notes;
			uint8						m_Length;
		};

		friend class					CChannel;

		CModule();
		~CModule();

		bool							Load(NFoo::CInputStream &);		// Loads any supported format
		bool							LoadMOD(NFoo::CInputStream &);	// Loads a .mod module
		bool							LoadXM(NFoo::CInputStream &);	// Loads a .xm module

		void							Start();						// Start playing
		void							Stop();							// Stop playing
		void							NextPattern();					// Jump to next pattern
		void							Player();						// Player code

		const CString&					Name()												const	{ return m_Name; }
		bool							Loaded()											const	{ return m_Loaded; }
		int								TickFrequency()										const	{ return m_TickFrequency; }

	private:
		void							Prepare();
		void							AllocateChannels(int);
		void							ProcessRow();
		void							ProcessTick();
		void							ProcessInstrument();

		void							SetBPM(int);

		//
		bool							m_Loaded;
        bool							m_Playing;
		CString							m_Name;
		TStaticVector<CInstrument>		m_Instruments;
		TStaticVector<CPattern>			m_Patterns;
		TStaticVector<CChannel>			m_Channels;
		TStaticVector<uint8>			m_PatternOrders;

        // Tracker specializations
		int8							m_Mode;				// Tracker Emulate Mode
		int8							m_PeriodScale;		// Linear, Amiga
        int8							m_EffectAmp; 		// 0 for .mod, 2 for .xm

        // Song
		uint8							m_InitialSpeed;		// Initial Speed
		uint8							m_InitialBPM;		// Initial BPM
        uint8							m_Speed;			// Current Song Speed
        uint8							m_Tick;				// Current Tick
        uint16							m_TickFrequency;	// Current Tick Frequency (Hz)
		uint8							m_GlobalVolume;		// Current Global Volume
		int16							m_CurrentRow;		// Current Row
		int16							m_CurrentPattern;	// Current Pattern
		int16							m_PatternCounter;	// Current Position in m_PatternOrders
		int16							m_SongLength;		// Length of Song
        
        // Effects
		uint8							m_PatternDelay;		// Current Pattern Delay        
	};

	//
	// Module Format (.mod, .xm)
	//
	class CModuleFormat : public NFoo::NClassRegistry::CClass
	{
	public:
		virtual bool CanHandle(const NFoo::CMime &)													pure;
		virtual bool Load(NFoo::CInputStream &, CModule &)											{ return false; }
		virtual bool Write(NFoo::COutputStream &, const CModule &)									{ return false; }
	};
}

#endif
