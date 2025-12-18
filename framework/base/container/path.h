// ----------------------------------------------------------------
// File: path.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FPath
// Description: Represents a path to a file or directory
// ----------------------------------------------------------------
class FPath
{
	enum class LConstruct
	{
		AUTO,
		FILENAME,
		DIRECTORY
	};

public:
	FPath() = default;
	FPath(const FPath& Other) = default;
	FPath(FPath&& rOther) noexcept = default;
	~FPath() = default;

	// Construct a path to a file or directory
	static FPath ConstructAuto(const FString& String) { return FPath(String, LConstruct::AUTO); }
	// Construct a path to a file
	static FPath ConstructFilename(const FString& String) { return FPath(String, LConstruct::FILENAME); }
	// Construct a path to a directory
	static FPath ConstructDirectory(const FString& String) { return FPath(String, LConstruct::DIRECTORY); }

	// Make empty
	void Clear();
	// Remove redundant .. in path
	void CleanUp();
	// Concatenate
	void Concatenate(const FPath&);
	// Replaces a sub path with another path and returns true on success
	bool Replace(const FPath& OldPath, const FPath& NewPath);
	// Convert path to lower case
	void MakeLowerCase();

	// Remove tail directory and keeps the filename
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

	// Create all directories in the path on disk
	bool CreateDirectoriesOnDisk() const;

	// Returns just the filename
	FPath GetFilename() const;
	// Returns all directories in the path
	FPath GetDirectories() const;
	// Returns a path from end and n levels up
	FPath GetTail(int nLevels) const;
	// Returns file extension
	FString GetFileExtension() const { return GetFileExtensionPtr(); }
	// Returns file extension as char pointer to avoid creating temp strings
	const char* GetFileExtensionPtr() const;
	// Returns filename with out extension
	FString GetFilenameWithoutExtension() const;
	// Returns the number of directories
	int GetNumDirectories() const;
	// Returns a pointer to the internal string representation
	const char* GetPtr() const { return m_Path.GetPtr(); }
	// Returns a const reference to the internal string representation
	const FString& GetString() const { return m_Path; }

	// Returns true if empty
	bool IsEmpty() const { return m_Path.IsEmpty(); }
	// Returns true if this path is relative
	bool IsRelative() const;
	// Returns true if this path is absolute
	bool IsAbsolute() const;
	// Returns true if this is a path to a file
	bool IsFilePath() const;
	// Returns true if this is a path to a directory
	bool IsDirectoryPath() const;
	// Returns true if this is a network path (\\domain\directory\)
	bool IsNetworkPath() const;

	// Returns a reference to the internal string representation
	operator const FString& () const { return GetString(); }
	// Assignment
	void operator = (const FPath& Other) { m_Path = Other.m_Path; }
	// Move assignment
	void operator = (FPath&& rOther) noexcept { m_Path = FMove(rOther.m_Path); }
	// Concatenate
	void operator += (const FPath& Path) { Concatenate(Path); }
	// Concatenate
	FPath operator + (const FPath& Path) const;
	// Returns true if the two strings are equal, otherwise false
	bool operator == (const FPath& Path) const { return m_Path == Path.m_Path; }
	// Returns true if the two strings are non-equal, otherwise false
	bool operator != (const FPath& Path) const { return m_Path != Path.m_Path; }
	// Returns true if the first character that does not match has a lesser value than the argument
	bool operator < (const FPath& Path) const { return m_Path < Path.m_Path; }
	// Returns true if the first character that does not match has a greater value than the argument
	bool operator > (const FPath& Path) const { return m_Path > Path.m_Path; }

private:
	FPath(const FString& Path) { m_Path = Path; }
	FPath(const FString& Path, LConstruct);

	bool BeginsWithSlash() const;
	bool EndsWithSlash() const;

private:
	FString m_Path;
};
