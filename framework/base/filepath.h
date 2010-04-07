// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: filepath.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FILEPATH
#define FRAMEWORK_FILEPATH

#include <framework/base/string.h>

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFilePath
// Description: Path and filename utility class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFilePath
{
public:
	FFilePath() { }
	FFilePath(const FString &, bool bForcePath = false);
	FFilePath(const char *, bool bForcePath = false);
	~FFilePath();

	void			Concat(const FFilePath &);

	void			StripPath();
	void			StripFilename();
	void			StripExtension();
	void			StripLastDirectory();

	void			SetFilename(const FString &);
	void			SetExtension(const FString &);

	FString 		GetPath() 			const;
	FString 		GetFile()			const;
	FString 		GetFileNoExt()		const;
	FString 		GetExtension()		const;
	const FString&	GetString()			const	{ return m_Path; }
	const char*		GetPtr()			const	{ return m_Path.GetPtr(); }

	bool			IsEmpty()			const	{ return m_Path.IsEmpty(); }
	bool			IsFile()			const;
	bool			IsDirectory()		const;

	operator const	FString& ()			const	{ return GetString(); }

private:
	bool			BeginsWithSlash()	const;
	bool			EndsWithSlash()		const;

private:
	FString			m_Path;
};

#endif
