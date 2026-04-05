// ----------------------------------------------------------------
// File: path.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/system/filesystem.h>
#include "path.h"

// ----------------------------------------------------------------
// Function:	FPath
// Description:	N/A
// ----------------------------------------------------------------
FPath::FPath(const FString& String, LConstruct Method) : m_Path(String)
{
	bool bPreviousWasSlash = false;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';

		if (m_Path[i] == '/' && bPreviousWasSlash)
			m_Path.RemoveAt(i--);
		else if (i > 0)
			bPreviousWasSlash = m_Path[i] == '/';
	}

	if (Method == LConstruct::FILENAME && IsDirectoryPath() && m_Path.GetLength() > 0)
		m_Path.PopBack();
	else if (Method == LConstruct::DIRECTORY && !IsDirectoryPath())
		m_Path += '/';
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FPath::Clear()
{
	m_Path.Clear();
}

// ----------------------------------------------------------------
// Function:	CleanUp
// Description:	N/A
// ----------------------------------------------------------------
void FPath::CleanUp()
{
	// Remove /./
	while (m_Path.Replace("/./", "/"));

	// Remove ./ from beginning
	if (m_Path.BeginsWith("./", true))
		m_Path.RemoveRange(0, 2);

	// Remove ../ if we can
	int FindPosition = 0;
	while ((FindPosition = m_Path.Find("/..", FindPosition)) > 0)
	{
		const int RemoveFrom = m_Path.FindReverse('/', FindPosition - 1) + 1;
		if (m_Path.GetSubstring(RemoveFrom, FindPosition) != "..")
		{
			m_Path.RemoveRange(RemoveFrom, FindPosition + 4);
			FindPosition = FMax(0, RemoveFrom - 1);
		}
		else
		{
			FindPosition += 3;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Concatenate
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::Replace(const FPath& OldPath, const FPath& NewPath)
{
	return m_Path.Replace(OldPath, NewPath);
}

// ----------------------------------------------------------------
// Function:	MakeLowerCase
// Description:	N/A
// ----------------------------------------------------------------
void FPath::MakeLowerCase()
{
	m_Path.MakeLowerCase();
}

// ----------------------------------------------------------------
// Function:	StripDirectories
// Description:	N/A
// ----------------------------------------------------------------
void FPath::StripDirectories()
{
	const int DelimiterPosition = m_Path.FindReverse('/');

	if (DelimiterPosition != -1)
		m_Path = FString(m_Path.GetPtr() + DelimiterPosition + 1);
}

// ----------------------------------------------------------------
// Function:	StripFilename
// Description:	N/A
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FPath::PopDirectory()
{
	const int Last = m_Path.FindReverse('/');
	if (Last != F_STRING_INVALID_POSITION)
	{
		const int First = m_Path.FindReverse('/', Last - 1) + 1;
		for (int i = First; i <= Last; i++)
			m_Path.RemoveAt(First);
	}
}

// ----------------------------------------------------------------
// Function:	SetFilename
// Description:	N/A
// ----------------------------------------------------------------
void FPath::SetFilename(const FString& Filename)
{
	if (!IsDirectoryPath())
		StripFilename();

	m_Path += Filename;
}

// ----------------------------------------------------------------
// Function:	SetFileExtension
// Description:	N/A
// ----------------------------------------------------------------
void FPath::SetFileExtension(const FString& Ext)
{
	F_ASSERT(Ext.GetLength() > 0);
	F_ASSERT_MSG(Ext[0] != '.', "Do not include . in file extension");

	if (IsDirectoryPath())
		return;

	StripFileExtension();

	m_Path += ".";
	m_Path += Ext;
}

// ----------------------------------------------------------------
// Function:	GetFilename
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetFilename() const
{
	if (IsDirectoryPath())
		return ConstructFilename("");

	return m_Path.GetSubstring(m_Path.FindReverse('/') + 1);
}

// ----------------------------------------------------------------
// Function:	GetDirectories
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetDirectories() const
{
	int i = m_Path.FindReverse('/');

	if (i == F_STRING_INVALID_POSITION)
		return ConstructDirectory("");

	return m_Path.GetSubstring(0, i + 1);
}

// ----------------------------------------------------------------
// Function:	GetTail
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetTail(int nLevels) const
{
	int i0 = m_Path.GetLength();

	while (i0 > 0 && nLevels-- >= 0)
		i0 = m_Path.FindReverse('/', i0 - 1);

	return m_Path.GetSubstring(i0 + 1);
}

// ----------------------------------------------------------------
// Function:	GetFilenameWithoutExtension
// Description:	N/A
// ----------------------------------------------------------------
FString FPath::GetFilenameWithoutExtension() const
{
	if (IsDirectoryPath())
		return "";

	const int i0 = m_Path.FindReverse('/');
	const int i1 = m_Path.FindReverse('.');

	return m_Path.GetSubstring(i0 + 1, i1);
}

// ----------------------------------------------------------------
// Function:	GetFileExtensionPtr
// Description:	N/A
// ----------------------------------------------------------------
const char* FPath::GetFileExtensionPtr() const
{
	if (IsDirectoryPath())
		return "";

	const int Pos = m_Path.FindReverse('.');
	if (Pos == F_STRING_INVALID_POSITION)
		return "";

	return m_Path.GetPtr() + Pos + 1;
}

// ----------------------------------------------------------------
// Function:	GetNumDirectories
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsRelative() const
{
	return !IsAbsolute() && !BeginsWithSlash();
}

// ----------------------------------------------------------------
// Function:	IsAbsolute
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsFilePath() const
{
	return !EndsWithSlash() && !m_Path.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	IsDirectoryPath
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsDirectoryPath() const
{
	return EndsWithSlash() || m_Path.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	IsNetworkPath
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsNetworkPath() const
{
	if (m_Path.GetLength() < 2)
		return false;

	return m_Path[0] == '/' && m_Path[1] == '/';
}

// ----------------------------------------------------------------
// Function:	BeginsWithSlash
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::BeginsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetFirst() == '/';
}

// ----------------------------------------------------------------
// Function:	EndsWithSlash
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::EndsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetLast() == '/';
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::operator + (const FPath& Path) const
{
	FPath Full = *this;
	Full.Concatenate(Path);
	return Full;
}

// ----------------------------------------------------------------
// Function:	CreateDirectoriesOnDisk
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::CreateDirectoriesOnDisk() const
{
	if (FFileSystem::DirectoryExists(GetDirectories()))
		return true;

	int iPosition = -1;
	while ((iPosition = m_Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
	{
		if (iPosition == 0)
			continue;

		const FString Directories = m_Path.GetSubstring(0, iPosition);

		if (!FFileSystem::DirectoryExists(Directories) && !FFileSystem::DirectoryCreate(Directories))
			return false;

		F_ASSERT(FFileSystem::DirectoryExists(Directories));
	}

	return true;
}
