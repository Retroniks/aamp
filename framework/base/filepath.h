// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: filepath.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FILEPATH
#define FRAMEWORK_FILEPATH

#include <framework/base/string.h>

namespace NFramework
{
	class CString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFilePath
	// Description: Path and filename utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
		CString 		GetFile()			const;
		CString 		GetFileNoExt()		const;
		CString 		GetExtension()		const;
		const CString&	GetString()			const	{ return m_Path; }
		const char*		GetPtr()			const	{ return m_Path.GetPtr(); }

		bool			IsEmpty()			const	{ return m_Path.IsEmpty(); }
		bool			IsFile()			const;
		bool			IsDirectory()		const;

		operator const CString& ()			const	{ return GetString(); }

	private:
		bool			BeginsWithSlash()	const;
		bool			EndsWithSlash()		const;

	private:
		CString			m_Path;
	};
}

#endif
