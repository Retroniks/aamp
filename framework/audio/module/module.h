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
		CString								m_Name;
		CString								m_Comment;
		CString								m_TrackerName;
		const char*							m_pFormat;
	};

	//
	// Module Player
	//
	class CModule : public CMusicModule
	{
	public:
		enum
		{
			NOTE_KEYOFF						= 0x7F,

			// Pattern effects
			PATTERNEFFECT_JUMP				= 0,
			PATTERNEFFECT_LOOP,
			PATTERNEFFECT_BREAK,

			// Instrument envelopes
			ENVELOPE_ON						= 0x1,
			ENVELOPE_SUSTAIN				= 0x2,
			ENVELOPE_LOOP					= 0x4,

			// Flags
			FLAG_RESET_PAN					= 0x1
		};

		//
		// Note
		//
		class CNote
		{
		public:
			CNote() : m_Note(-1), m_iInstrument(-1), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0) { }

			uint8						GetEffectParam0()									const	{ return m_EffectParam >> 4; }
			uint8						GetEffectParam1()									const	{ return m_EffectParam & 0xF; }

			int8						m_Note;
			int8						m_iInstrument;

			uint8						m_Effect;
			uint8						m_EffectParam;
			uint8						m_VolumeColumn;

			uint16						m_Index;
		};

		//
		// Pattern
		//
		class CPattern
		{
		public:
			void						AddNote(const CNote &Note);
			const CNote&				GetNote(int Index);

			TVector<CNote>				m_Notes;
			uint16						m_Length;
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

			CSample*					GetSampleForNote(int Note)									{ return m_Samples[m_SampleTable[Note]]; }
			bool						HasVolumeEnvelope()									const	{ return m_VolEnvelopeFlags & ENVELOPE_ON; }
			bool						HasPanningEnvelope()								const	{ return m_PanEnvelopeFlags & ENVELOPE_ON; }

			//
			bool						m_Valid;

			// Samples
			uint8						m_SampleTable[96];
			TStaticVector<CSample*>		m_Samples;

			// Envelopes
			uint8						m_VolEnvelopeFlags;
			TStaticVector<uint8>		m_VolEnvelopeTable;
			uint16						m_VolSustainPoint;
			uint16						m_VolLoopStart;
			uint16						m_VolLoopEnd;

			uint8						m_PanEnvelopeFlags;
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
			// Abstract functions that should be implemented by a tracker emulation layer
			virtual ~CChannel()			{ }

			virtual void				OnReset()													pure;
			virtual void				HandleNote(const CNote &)									pure;
			virtual void				UpdateEffects(int Tick)										pure;

			virtual int					ComputePeriod(int Note, int FineTune)						pure;
			virtual int					ComputeFrequency(int Period)								pure;
			virtual int					ComputeChannelVolume()										pure;
			virtual int					ComputeChannelPan()											pure;

			// Non-abstract functions
			void						Initialize(CModule *pModule, CMixerVoice *pVoice);
			void						Reset();
			void						ResetPatternRepeat();
			void						ApplyMixerChanges();
			void						StopSample();
			void						SetPan(int); // Need to be public as some modules has to set a default pan

			bool						IsPlaying()											const	{ return m_pMixerVoice->IsEnabled(); }
			CMixerVoice*				GetMixerVoice()										const	{ return m_pMixerVoice; }

		protected:
			enum
			{
				CHANGE_PERIOD			= 0x1,
				CHANGE_VOLUME			= 0x2,
				CHANGE_PAN				= 0x4
			};

			void						SetSample(CSample *);		// Assign sample parameters to channel
			void						SetSamplePosition(int);
			void						TrigSample();

			void						SetPeriod(int);
			void						SetPeriodAdd(int);
			void						SetVolume(int);
			void						SetVolumeAdd(int);

			// Module Access
			void						SetModuleBPM(int BPM)										{ m_pModule->SetBPM(BPM); }
			void						SetModuleSpeed(int Speed)									{ m_pModule->m_Speed = Speed; }
			void						SetModulePatternEffect(int v)								{ m_pModule->m_PatternEffect = v; }
			void						SetModulePatternEffectParam(int v)							{ m_pModule->m_PatternEffectParam = v; }
			void						SetModulePatternDelay(int v)								{ m_pModule->m_PatternDelay = v; }
			void						SetModuleGlobalVolume(int v);
			int							GetModuleGlobalVolume()								const	{ return m_pModule->m_GlobalVolume; }
			int							GetModuleCurrentRow()								const	{ return m_pModule->m_CurrentRow; }		
			int							GetModuleSpeed()									const	{ return m_pModule->m_Speed; }		
			int							GetModuleTick()										const	{ return m_pModule->m_Tick; }		

			void						ReportChange(int b)											{ m_Changes |= b; }
			bool						IsValidNote(int iInst, int Note)					const	{ return m_pModule->IsValidNote(iInst, Note); }
			bool						IsValidInstrument(int iInst)						const	{ return m_pModule->IsValidInstrument(iInst); }

			// Flags
			bool						m_Muted;

			CModule*					m_pModule;					// Pointer to module
			uint8						m_Changes;					// Mixer changes made in a tick (period, volume, pan)

			CNote						m_Note;						// Current note
			uint8						m_PrevEffect;
			uint8						m_PrevEffectParam;
			CInstrument*				m_pInstrument;				// Active instrument
			CSample*					m_pSample;					// Active sample
			int16						m_iInstrument;				// Last instrument number
			int16						m_NoteNumber;				// Last played note number
			int16						m_Period;					// Current channel period
			int8						m_Volume;					// Current channel volume (0 - 64)
			uint8						m_Pan;						// Current channel pan (0 - 255)

			uint16						m_FadeOutVolume;			// 0x0 - 0x8000
			int8						m_VolumeAdd;				// Used by effects (tremolo)
			int16						m_PeriodAdd;				// Used by effects (vibrato & arpeggio)
			int16						m_PeriodInstAdd;			// Used by instrument auto-vibrato

			int16						m_PatternRepeatStart;
			int16						m_PatternRepeatCount;

		private:
			CMixerVoice*				m_pMixerVoice;				// Pointer to a internal channel
		};

		friend class					CChannel;

		CModule();
		~CModule();

		void							Clear();
		bool							Load(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads any supported format
		bool							LoadMOD(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .mod module
		bool							LoadMTM(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .mtm module
		bool							LoadS3M(NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .s3m module
		bool							LoadXM (NFoo::CInputStream &, CModuleInfo * = 0x0);	// Loads a .xm module

		// Play control
		void							StartPlayer();										// Start playing
		void							StopPlayer();										// Stop playing
		void							TooglePause();										// Pause
		void							PlayTick();											// Player code
		void							JumpToNextPattern();								// Jump to next pattern

		// Access 
		bool							IsReady()											const	{ return m_Ready; }
		bool							IsPlaying()											const	{ return m_Playing; }
		int								GetBPM()											const	{ return m_BPM; }
		int								GetCurrentRow()										const	{ return m_CurrentRow; }
		int								GetCurrentPattern()									const	{ return m_CurrentPattern; }
		int								GetSongPositon()									const	{ return m_SongPosition; }
		int								GetSongLength()										const	{ return m_PatternOrders.GetLength(); }
		uint8							GetFlags()											const	{ return m_Flags; }
		uint8							GetFormatFlags()									const	{ return m_FormatFlags; }
		int								GetNumChannels()									const	{ return m_Channels.GetLength(); }
		const TStaticVector<CChannel*>&	GetChannels()										const	{ return m_Channels; }
		CInstrument&					GetInstrument(int i)										{ return m_Instruments[i]; }
		void							SetMasterVolume(uint8 Volume)								{ m_MasterVolume = Volume; }
		void							SetLooped(bool b)											{ m_Looped = b; }

	private:
		void							PrepareForPlaying();
		void							SetBPM(int);
		void							ProcessRow();
		void							ProcessEffects();
		void							ProcessInstrument();

		bool							IsLastPattern()										const;
		bool							IsValidNote(int iInst, int Note)					const;
		bool							IsValidInstrument(int iInst)						const;
		template <class T> void			AllocateChannels(int Num);
		void							AllocateInternalChannels();
		void							ReleaseInternalChannels();

		//
		bool							m_Ready;				// If loaded
		bool							m_Playing;				// If playing
		bool							m_Looped;				// If looped
		uint8							m_Flags;				// Flags
		uint8							m_FormatFlags;			// Flags that can be used by formats
		uint8							m_MasterVolume;			// 0 - 64

		// Tracker specializations
		int8							m_Mode;					// Tracker Emulate Mode

        // Song
		uint8							m_InitialSpeed;			// Initial Speed
		uint8							m_InitialBPM;			// Initial BPM
        uint8							m_Speed;				// Song Speed
        uint16							m_BPM;					// Tempo
        uint8							m_Tick;					// Current Tick
		uint8							m_GlobalVolume;			// 0 - 64
		int16							m_CurrentRow;			// Pattern Row
		int16							m_CurrentPattern;		// Current Pattern
		int16							m_SongPosition;			// Current Position in m_PatternOrders
		uint16							m_RestartPosition;

		TStaticVector<CInstrument>		m_Instruments;
		TStaticVector<CPattern>			m_Patterns;
		TStaticVector<CChannel*>		m_Channels;
		TVector<uint8>					m_PatternOrders;

		// Pattern Effects
		int8							m_PatternEffect;
		uint16							m_PatternEffectParam;
		uint8							m_PatternDelay;			// Current Pattern Delay        

		// Internal
		CMixerChunk*					m_pMixerVoices;
	};

	template <class T>
	void CModule::AllocateChannels(int Num)
	{
		m_Channels.SetLength(Num);

		for (int i = 0; i < Num; i++)
			m_Channels[i] = new T;
	}

	//
	// Module Format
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
