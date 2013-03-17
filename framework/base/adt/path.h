// ----------------------------------------------------------------
// File: path.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/string.h>

class FString;

// ----------------------------------------------------------------
// Class:		FPath
// Description: Represents a path with or without a filename
// ----------------------------------------------------------------
class FPath
{
public:
	FPath() { }
	~FPath() { }

	// Construct a path to a file
	static FPath FilenameConstruct(const FString& String) { return FPath(String, true); }
	// Construct a path to a directory
	static FPath DirectoryConstruct(const FString& String) { return FPath(String, false); }

	// Make empty
	void Clear();
	// Remove redundant ..
	void CleanUp();
	// Concatenate
	void Concatenate(const FPath&);

	// Remove trailing directory. Will keep filename
	void PopDirectory();
	// Remove directories
	void StripDirectories();
	// Remove filename
	void StripFilename();
	// Remove file extension
	void StripFileExtension();

	// Replace filename
	void SetFilename(const FString&);
	// Replace file extension
	void SetFileExtension(const FString&);

	// Returns just the filename
	FPath GetFilename() const;
	// Returns all directories
	FPath GetDirectories() const;
	// Returns file extension
	FString GetFileExtension() const;
	// Returns filename with out extension
	FString GetFilenameWithoutExtension() const;
	// Returns the number of directories
	int GetNumDirectories() const;
	// Returns a pointer to the internal string representation
	const char* GetPtr() const { return m_Path.GetPtr(); }
	// Returns a reference to the internal string representation
	const FString& GetString() const { return m_Path; }

	// Returns true if empty
	bool IsEmpty() const { return m_Path.IsEmpty(); }
	// Returns true if a filename is present
	bool IsFilename() const;
	// Returns true if no filename is present
	bool IsDirectory() const;

	// Returns a reference to the internal string representation
	operator const FString& () const { return GetString(); }
	// Concatenate
	void operator += (const FPath& Path) { Concatenate(Path); }
	// Concatenate
	FPath operator + (const FPath& Path) const;

private:
	FPath(const FString& Path) { m_Path = Path; }
	FPath(const FString& Path, bool bIsFilename);

	bool BeginsWithSlash() const;
	bool EndsWithSlash() const;

private:
	FString m_Path;
};
