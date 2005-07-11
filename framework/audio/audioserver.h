// ----------------------------------------------------------------
// File: audioserver.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

namespace NFW
{
	//
	// Abstract Audio Server
	//
	class CAudioServer
	{
	public:
		enum
		{
			EModule_XM,
			EModule_MOD,
			EModule_S3M,
			EModule_OGG,
		};

		//
		// Sound
		//
		class CSound
		{
		};

		//
		// Music Module
		//
		class CMoudle
		{
		protected:
			int m_Type;
		};


		virtual						~CAudioServer() { Halt(); }

		virtual bool				Start();
		virtual bool				Halt();

		virtual void				PlaySound(const CSound &, uint8 _Channel, uint8 _Volume);
		virtual void				PlayModule(const CModule &);
	};
}