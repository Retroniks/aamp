// ----------------------------------------------------------------
// File: path.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/system/filesystem.h>
#include "path.h"

// ----------------------------------------------------------------
// Function:	FPath
// Description: N/A
// ----------------------------------------------------------------
FPath::FPath(const FString& String, bool bIsFilename)
{
	m_Path = String;

	bool bPreviousWasSlash = false;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';

		if (m_Path[i] == '/' && bPreviousWasSlash)
			m_Path.RemoveAt(i--);
		else
			bPreviousWasSlash = m_Path[i] == '/';
	}

	if (bIsFilename && IsDirectoryPath() && m_Path.GetLength() > 0)
		m_Path.PopBack();
	else if (!bIsFilename && !IsDirectoryPath())
		m_Path += '/';

	// Just to verify
	if (m_Path.IsNonEmpty())
	{
		F_ASSERT(bIsFilename == IsFilePath());
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FPath::Clear()
{
	m_Path.Clear();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description: N/A
// ----------------------------------------------------------------
void FPath::CleanUp()
{
	// Remove ../ if we can
	int FindPosition;
	while ((FindPosition = m_Path.Find("/..")) > 0)
	{
		const int RemoveFrom = m_Path.FindReverse('/', FindPosition - 1) + 1;
		m_Path.RemoveRange(RemoveFrom, FindPosition + 4);
	}

	// Remove /./
	m_Path.Replace("/./", "");
	if (m_Path.BeginsWith("./", true))
		m_Path.RemoveRange(0, 2);
}

// ----------------------------------------------------------------
// Function:	Concatenate
// Description: N/A
// ----------------------------------------------------------------
void FPath::Concatenate(const FPath& Path)
{
	if (IsEmpty())
	{
		m_Path = Path;
		return;
	}

	F_ASSERT(IsDirectoryPath());
	F_ASSERT(!Path.BeginsWithSlash());

	m_Path += Path;
}

// ----------------------------------------------------------------
// Function:	Replace
// Description: N/A
// ----------------------------------------------------------------
bool FPath::Replace(const FPath& OldPath, const FPath& NewPath)
{
	return m_Path.Replace(OldPath, NewPath);
}

// ----------------------------------------------------------------
// Function:	MakeLowerCase
// Description: N/A
// ----------------------------------------------------------------
void FPath::MakeLowerCase()
{
	m_Path.MakeLowerCase();
}

// ----------------------------------------------------------------
// Function:	StripDirectories
// Description: N/A
// ----------------------------------------------------------------
void FPath::StripDirectories()
{
	const int DelimiterPosition = m_Path.FindReverse('/');

	if (DelimiterPosition != -1)
		m_Path = FString(m_Path.GetPtr() + DelimiterPosition + 1);
}

// ----------------------------------------------------------------
// Function:	StripFilename
// Description: N/A
// ----------------------------------------------------------------
void FPath::StripFilename()
{
	if (IsDirectoryPath())
		return;

	int i = m_Path.FindReverse('/');

	if (i >= 0)
	{
		i++;
		while (m_Path.GetLength() > i)
			m_Path.PopBack();
	}
	else
		m_Path.Clear();
}

// ----------------------------------------------------------------
// Function:	StripFileExtension
// Description: N/A
// ----------------------------------------------------------------
void FPath::StripFileExtension()
{
	if (IsDirectoryPath())
		return;

	const int iPoint = m_Path.FindReverse('.');
	const int iSlash = m_Path.FindReverse('/');

	if (iPoint >= 0 && iPoint > iSlash)
	{
		while (m_Path.GetLength() > iPoint)
			m_Path.PopBack();
	}
}

// ----------------------------------------------------------------
// Function:	PopDirectory
// Description: N/A
// ----------------------------------------------------------------
void FPath::PopDirectory()
{
	int Last = m_Path.FindReverse('/');
	int First = m_Path.FindReverse('/', Last - 1);

	if (Last != F_STRING_INVALID_POSITION)
	{
		First++;

		for (int i = First; i <= Last; i++)
			m_Path.RemoveAt(First);
	}
}

// ----------------------------------------------------------------
// Function:	SetFilename
// Description: N/A
// ----------------------------------------------------------------
void FPath::SetFilename(const FString& Filename)
{
	F_ASSERT(Filename.GetLength() > 0);

	if (!IsDirectoryPath())
		StripFilename();

	m_Path += Filename;
}

// ----------------------------------------------------------------
// Function:	SetFileExtension
// Description: N/A
// ----------------------------------------------------------------
void FPath::SetFileExtension(const FString& Ext)
{
	F_ASSERT(Ext.GetLength() > 0);
	F_ASSERT2(Ext[0] != '.', "Do not include . in file extension");

	if (IsDirectoryPath())
		return;

	StripFileExtension();

	m_Path += ".";
	m_Path += Ext;
}

// ----------------------------------------------------------------
// Function:	GetFilename
// Description: N/A
// ----------------------------------------------------------------
FPath FPath::GetFilename() const
{
	if (IsDirectoryPath())
		return ConstructFilename("");

	const int i0 = m_Path.FindReverse('/');
	const int i1 = m_Path.GetLength();

	return m_Path.GetSubstring(i0 + 1, i1);
}

// ----------------------------------------------------------------
// Function:	GetDirectory
// Description: N/A
// ----------------------------------------------------------------
FPath FPath::GetDirectory() const
{
	F_ASSERT(IsDirectoryPath());

	const int i0 = m_Path.FindReverse('/', m_Path.GetLength() - 2);
	const int i1 = m_Path.GetLength();

	return m_Path.GetSubstring(i0 + 1, i1);
}

// ----------------------------------------------------------------
// Function:	GetFilenameWithoutExtension
// Description: N/A
// ----------------------------------------------------------------
FPath FPath::GetFilenameWithoutExtension() const
{
	if (IsDirectoryPath())
		return FPath::ConstructFilename("");

	const int i0 = m_Path.FindReverse('/');
	const int i1 = m_Path.FindReverse('.');

	return FPath::ConstructFilename(m_Path.GetSubstring(i0+1, i1));
}

// ----------------------------------------------------------------
// Function:	GetFileExtension
// Description: N/A
// ----------------------------------------------------------------
FString FPath::GetFileExtension() const
{
	if (IsDirectoryPath())
		return "";

	int Pos = m_Path.FindReverse('.');
	if (Pos == F_STRING_INVALID_POSITION)
		return "";

	return FString(m_Path.GetPtr() + Pos + 1);
}

// ----------------------------------------------------------------
// Function:	GetDirectories
// Description: N/A
// ----------------------------------------------------------------
FPath FPath::GetDirectories() const
{
	int i = m_Path.FindReverse('/');

	if (i == F_STRING_INVALID_POSITION)
		return ConstructDirectory("");

	return m_Path.GetSubstring(0, i+1);
}

// ----------------------------------------------------------------
// Function:	GetNumDirectories
// Description: N/A
// ----------------------------------------------------------------
int FPath::GetNumDirectories() const
{
	int i = m_Path.GetLength() - 1;
	int nDirectories = 0;

	while (i > 0)
	{
		if (m_Path[i--] == '/')
			nDirectories++;
	}

	return nDirectories;
}

// ----------------------------------------------------------------
// Function:	IsRelative
// Description: N/A
// ----------------------------------------------------------------
bool FPath::IsRelative() const
{
	return !IsAbsolute() && !BeginsWithSlash();
}

// ----------------------------------------------------------------
// Function:	IsAbsolute
// Description: N/A
// ----------------------------------------------------------------
bool FPath::IsAbsolute() const
{
#ifdef F_PLATFORM_WINDOWS
	return m_Path.IsValidIndex(1) ? m_Path[1] == ':' : false;
#else
	return BeginsWithSlash();
#endif
}

// ----------------------------------------------------------------
// Function:	IsFilePath
// Description: N/A
// ----------------------------------------------------------------
bool FPath::IsFilePath() const
{
	return !EndsWithSlash() && !m_Path.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	IsDirectoryPath
// Description: N/A
// ----------------------------------------------------------------
bool FPath::IsDirectoryPath() const
{
	return EndsWithSlash() || m_Path.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	BeginsWithSlash
// Description: N/A
// ----------------------------------------------------------------
bool FPath::BeginsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetFirst() == '/';
}

// ----------------------------------------------------------------
// Function:	EndsWithSlash
// Description: N/A
// ----------------------------------------------------------------
bool FPath::EndsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetLast() == '/';
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: N/A
// ----------------------------------------------------------------
FPath FPath::operator + (const FPath& Path) const
{
	FPath Full = *this;
	Full.Concatenate(Path);
	return Full;
}

// ----------------------------------------------------------------
// Function:	CreateDirectoriesOnDisk
// Description: N/A
// ----------------------------------------------------------------
bool FPath::CreateDirectoriesOnDisk() const
{
	if (FFileSystem::DirectoryExists(GetDirectories()))
		return true;

	int iPosition = -1;
	while ((iPosition = m_Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
	{
		const FString Directories = m_Path.GetSubstring(0, iPosition);

		FFileSystem::DirectoryCreate(Directories);

		if (!FFileSystem::DirectoryExists(Directories))
		{
			FLog::Warning("Failed to create directory '%s'", Directories.GetPtr());
			return false;
		}
	}

	return true;
}
