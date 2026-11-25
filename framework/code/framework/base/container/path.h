// ----------------------------------------------------------------
// File: path.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/base/container/stringview.h>
#include <framework/base/hash/hashtraits.h>

// ----------------------------------------------------------------
// Class:		FPath
// Description:	Represents a path to a file or directory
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
	static FPath ConstructAuto(const FString& String) { return FPath(String, LConstruct::AUTO, false); }
	// Construct a path to a file
	static FPath ConstructFilename(const FString& String) { return FPath(String, LConstruct::FILENAME, false); }
	// Construct a path to a directory
	static FPath ConstructDirectory(const FString& String) { return FPath(String, LConstruct::DIRECTORY, false); }
	// Construct a normalized path to a file or directory
	static FPath ConstructNormalizedAuto(const FString& String) { return FPath(String, LConstruct::AUTO, true); }
	// Construct a normalized path to a file
	static FPath ConstructNormalizedFilename(const FString& String) { return FPath(String, LConstruct::FILENAME, true); }
	// Construct a normalized path to a directory
	static FPath ConstructNormalizedDirectory(const FString& String) { return FPath(String, LConstruct::DIRECTORY, true); }

	// Make empty
	void Clear();
	// Resolve . and .. segments in the path
	void Normalize();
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
	// Returns a normalized copy
	FPath GetNormalized() const;
	// Returns this path if absolute otherwise Root + this
	FPath GetAbsolute(const FPath& Root) const;
	// Returns this path relative to Base. Both this and Base must be normalized and either both absolute or both relative. Returns *this for incompatible roots
	FPath GetRelative(const FPath& Base) const;
	// Returns a path from end and n levels up
	FPath GetTail(int nLevels) const;
	// Returns the drive root ("C:/" on Windows, "/" on POSIX)
	FPath GetDrive() const;
	// Returns file extension
	FString GetFileExtension() const { return GetFileExtensionPtr(); }
	// Returns a const reference to the POSIX string representation
	const FString& GetPosixString() const { return m_Path; }
	// Returns a view of the POSIX string representation
	FStringView GetPosixStringView() const { return m_Path; }
	// Returns the path string with backslashes for use with Windows APIs
	FString GetWindowsString() const;
	// Returns a hash that is equal for paths that compare equal
	uint32 GetHash() const;
	// Returns file extension as char pointer to avoid creating temp strings
	const char* GetFileExtensionPtr() const;
	// Returns filename with out extension
	FString GetFilenameWithoutExtension() const;
	// Returns the number of directories
	int GetNumDirectories() const;
	// Returns a pointer to the internal string representation
	auto GetPtr() const { return m_Path.GetPtr(); }
	// Returns the length of the path string
	auto GetLength() const { return m_Path.GetLength(); }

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
	// Returns true if this path begins with a virtual drive prefix
	bool IsVirtualPath() const;
	// Returns true if this path is a network path (\\domain\directory\)
	bool IsNetworkPath() const;
	// Returns true if this is a root path (e.g. "/", "C:/" or "data:/")
	bool IsRootPath() const;
	// Returns true if this path escapes the current working directory
	bool IsEscaping() const;
	// Returns true if the path contains no . or .. segments that can be resolved
	bool IsNormalized() const;

	// Returns a reference to the internal string representation
	operator const FString& () const { return GetPosixString(); }
	// Assignment
	void operator = (const FPath& Other) { m_Path = Other.m_Path; }
	// Move assignment
	void operator = (FPath&& rOther) noexcept { m_Path = FMove(rOther.m_Path); }
	// Concatenate
	void operator += (const FPath& Path) { Concatenate(Path); }
	// Concatenate
	FPath operator + (const FPath& Path) const;
	// Returns true if the two strings are equal, otherwise false
	bool operator == (const FPath& Path) const;
	// Returns true if the two strings are non-equal, otherwise false
	bool operator != (const FPath& Path) const { return !(*this == Path); }
	// Returns true if the first character that does not match has a lesser value than the argument
	bool operator < (const FPath& Path) const;
	// Returns true if the first character that does not match has a greater value than the argument
	bool operator > (const FPath& Path) const { return Path < *this; }

	// Deserialize
	friend FReader& operator >> (FReader&, FPath&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FPath&);

private:
	FPath(const FString& Path) { m_Path = Path; }
	FPath(const FString& Path, LConstruct, bool bNormalize);

	bool BeginsWithSlash() const;
	bool EndsWithSlash() const;

private:
	FString m_Path;
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FPath>
// Description:	Specialization for FPath
// ----------------------------------------------------------------
template <>
struct FHashTraits<FPath>
{
	static F_INLINE uint32 Hash(const FPath& Key) { return Key.GetHash(); }
	static F_INLINE bool IsEqual(const FPath& A, const FPath& B) { return A == B; }
};
