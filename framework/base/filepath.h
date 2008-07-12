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
		CFilePath(const CString &);
		~CFilePath();

		void			Concat(const CFilePath &);

		void			StripPath();
		void			StripFilename();
		void			StripExtension();

		void			SetExtension(const CString &);

		CString 		GetPath() 			const;
		CString 		GetFilename()		const;
		CString 		GetExtension()		const;

		bool			IsPathOnly()		const;
		bool			BeginsWithSlash()	const;
		bool			EndsWithSlash()		const;

		operator const CString& ()			const	{ return m_Path; }

	private:
		CString			m_Path;
	};
}

#endif
