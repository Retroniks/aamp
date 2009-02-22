// ----------------------------------------------------------------
// File: filepath.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FILEPATH
#define FRAMEWORK_FILEPATH

#include <framework/base/string.h>

namespace NFramework
{
	class CString;

	class CFilePath
	{
	public:
		CFilePath() { }
		CFilePath(const CString &, bool bForcePath = false);
		CFilePath(const char *, bool bForcePath = false);
		~CFilePath();

		void			Concat(const CFilePath &);

		void			StripPath();
		void			StripFilename();
		void			StripExtension();
		void			StripLastDirectory();

		void			SetFilename(const CString &);
		void			SetExtension(const CString &);

		CString 		GetPath() 			const;
		CString 		GetFilename()		const;
		CString 		GetExtension()		const;

		bool			IsEmpty()			const	{ return m_Path.IsEmpty(); }
		bool			IsPathOnly()		const;
		bool			BeginsWithSlash()	const;
		bool			EndsWithSlash()		const;

		operator const CString& ()			const	{ return m_Path; }

	private:
		CString			m_Path;
	};
}

#endif
