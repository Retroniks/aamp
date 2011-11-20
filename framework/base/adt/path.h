// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: path.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/string.h>

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPath
// Description: Path and filename utility class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPath
{
public:
	FPath() { }
	FPath(const FString&, bool bForcePath = false);
	FPath(const char*, bool bForcePath = false);
	~FPath();

	void Concat(const FPath&);

	void PopDirectory();

	void StripPath();
	void StripFilename();
	void StripFileExt();

	void SetFile(const FString&);
	void SetFileExt(const FString&);

	FString GetPath() const;
	FString GetFile() const;
	FString GetFileExt() const;
	FString GetFileNoExt() const;
	const char* GetPtr() const { return m_Path.GetPtr(); }
	const FString& GetString() const { return m_Path; }

	bool IsFile() const;
	bool IsEmpty() const { return m_Path.IsEmpty(); }
	bool IsDirectory() const;

	operator const	FString& () const { return GetString(); }

private:
	bool BeginsWithSlash() const;
	bool EndsWithSlash() const;

private:
	FString m_Path;
};
