// ----------------------------------------------------------------
// File: path.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/platform/filesystem.h>
#include "path.h"

// ----------------------------------------------------------------
// Function:	FPath
// Description:	N/A
// ----------------------------------------------------------------
FPath::FPath(const FString& String, LConstruct Method, bool bNormalize) : m_Path(String)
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

	if (bNormalize)
		Normalize();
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
// Function:	Normalize
// Description:	N/A
// ----------------------------------------------------------------
void FPath::Normalize()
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
			// Handle "/.." at end of string with no trailing slash
			if (FindPosition + 3 == m_Path.GetLength())
			{
				m_Path.RemoveRange(RemoveFrom, m_Path.GetLength());
				break;
			}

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
	F_ASSERT(Path.IsRelative());
	F_ASSERT(IsDirectoryPath());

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
// Function:	PopDirectory
// Description:	N/A
// ----------------------------------------------------------------
void FPath::PopDirectory()
{
	const int iLast = m_Path.FindReverse('/');
	if (iLast != F_STRING_INVALID_POSITION)
	{
		const int iFirst = m_Path.FindReverse('/', iLast - 1) + 1;
		for (int i = iFirst; i <= iLast; i++)
			m_Path.RemoveAt(iFirst);
	}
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
// Function:	CreateDirectoriesOnDisk
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::CreateDirectoriesOnDisk() const
{
	return FFileSystem::CreateDirectories(GetDirectories());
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
// Function:	GetNormalized
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetNormalized() const
{
	FPath Result = *this;
	Result.Normalize();
	return Result;
}

// ----------------------------------------------------------------
// Function:	GetAbsolute
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetAbsolute(const FPath& Root) const
{
	return IsAbsolute() ? *this : Root + *this;
}

// ----------------------------------------------------------------
// Function:	GetRelative
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetRelative(const FPath& Base) const
{
	F_ASSERT(IsNormalized());
	F_ASSERT(Base.IsNormalized());
	F_ASSERT(IsAbsolute() == Base.IsAbsolute());

	const FString& BaseStr = Base.GetPosixString();
	const FString TargetDirStr = GetDirectories().GetPosixString();
	const FPath TargetFilename = GetFilename();

#ifdef F_PLATFORM_WINDOWS
	// Return *this when the paths are on different drives (e.g. C:/ vs D:/)
	if (BaseStr.GetLength() >= 2 && BaseStr[1] == ':' &&
		TargetDirStr.GetLength() >= 2 && TargetDirStr[1] == ':' &&
		FStringTools::ToLower(BaseStr[0]) != FStringTools::ToLower(TargetDirStr[0]))
		return *this;
#endif

	// Return *this when both are network paths with different UNC roots (//server/share/)
	if (Base.IsNetworkPath() && IsNetworkPath())
	{
		auto ExtractUNCRoot = [](const FString& Path) -> FString
		{
			int nSlash = 0;
			for (int i = 2; i < Path.GetLength(); i++)
			{
				if (Path[i] == '/' && ++nSlash == 2)
					return Path.GetSubstring(0, i + 1);
			}
			return Path;
		};

		const FString BaseRoot = ExtractUNCRoot(BaseStr);
		const FString TargetRoot = ExtractUNCRoot(TargetDirStr);
#ifdef F_PATH_CASE_INSENSITIVE
		if (BaseRoot.CompareCaseInsensitive(TargetRoot) != 0)
			return *this;
#else
		if (BaseRoot.Compare(TargetRoot) != 0)
			return *this;
#endif
	}

	// Find the length of the longest common prefix aligned to a '/' boundary
	const int BaseLength = BaseStr.GetLength();
	const int DirLength = TargetDirStr.GetLength();
	const int ScanLength = BaseLength < DirLength ? BaseLength : DirLength;

	int CommonLength = 0;
	int i = 0;

	for (; i < ScanLength; i++)
	{
#ifdef F_PATH_CASE_INSENSITIVE
		const char B = FStringTools::ToLower(BaseStr[i]);
		const char T = FStringTools::ToLower(TargetDirStr[i]);
#else
		const char B = BaseStr[i];
		const char T = TargetDirStr[i];
#endif
		if (B != T)
			break;
		if (BaseStr[i] == '/')
			CommonLength = i + 1;
	}

	// If both strings were fully consumed, the entire prefix is shared
	if (i == BaseLength && i == DirLength)
		CommonLength = ScanLength;

	// Emit one ../ for each directory remaining in Base after the common prefix
	FString Result;
	Result.Reserve((BaseLength - CommonLength) * 3 / 2 + (DirLength - CommonLength) + TargetFilename.GetLength()); // Upper bound estimate

	for (int j = CommonLength; j < BaseLength; j++)
	{
		if (BaseStr[j] == '/')
			Result += "../";
	}

	// Append remaining target directories and filename
	if (CommonLength < DirLength)
		Result += TargetDirStr.GetSubstring(CommonLength);
	if (TargetFilename.IsFilePath())
		Result += TargetFilename.GetPosixString();

	return ConstructAuto(Result);
}

// ----------------------------------------------------------------
// Function:	GetTail
// Description:	N/A
// ----------------------------------------------------------------
FPath FPath::GetTail(int nLevels) const
{
	F_ASSERT(nLevels >= 0);

	int i0 = m_Path.GetLength();

	while (i0 > 0 && nLevels-- >= 0)
		i0 = m_Path.FindReverse('/', i0 - 1);

	return m_Path.GetSubstring(i0 + 1);
}

// ----------------------------------------------------------------
// Function:	GetDrive
// Description:	Returns the drive root ("C:/" on Windows, "/" on POSIX)
// ----------------------------------------------------------------
FPath FPath::GetDrive() const
{
	F_ASSERT(!IsRelative());

#ifdef F_PLATFORM_WINDOWS
	if (m_Path.GetLength() >= 3 && m_Path[1] == ':')
		return ConstructDirectory(FStringFormat("%c:/", FStringTools::ToUpper(m_Path[0])));
	return FPath();
#else
	return ConstructDirectory("/");
#endif
}

// ----------------------------------------------------------------
// Function:	GetWindowsString
// Description:	N/A
// ----------------------------------------------------------------
FString FPath::GetWindowsString() const
{
	FString Result = m_Path;
	for (int i = 0; i < Result.GetLength(); i++)
	{
		if (Result[i] == '/')
			Result[i] = '\\';
	}
	return Result;
}

// ----------------------------------------------------------------
// Function:	GetHash
// Description:	N/A
// ----------------------------------------------------------------
uint32 FPath::GetHash() const
{
#ifdef F_PATH_CASE_INSENSITIVE
	return FHash32(m_Path.GetLowerCase());
#else
	return FHash32(m_Path);
#endif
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

	// Dot must be in the filename, not in a directory component
	if (Pos <= m_Path.FindReverse('/'))
		return "";

	return m_Path.GetPtr() + Pos + 1;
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

	// Dot must be in the filename, not in a directory component
	if (i1 <= i0)
		return m_Path.GetSubstring(i0 + 1);

	return m_Path.GetSubstring(i0 + 1, i1);
}

// ----------------------------------------------------------------
// Function:	GetNumDirectories
// Description:	N/A
// ----------------------------------------------------------------
int FPath::GetNumDirectories() const
{
	int i = m_Path.GetLength() - 1;
	int nDirectories = 0;

	for (; i > 0; i--)
	{
		if (m_Path[i] == '/' && m_Path[i - 1] != ':')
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
// Function:	IsVirtualPath
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsVirtualPath() const
{
	int iSlash = m_Path.Find('/');
	const int iBackslash = m_Path.Find('\\');
	if (iBackslash != F_STRING_INVALID_POSITION && (iSlash == F_STRING_INVALID_POSITION || iBackslash < iSlash))
		iSlash = iBackslash;

	const int iColon = m_Path.Find(':');
	return iColon >= 2 && (iSlash == F_STRING_INVALID_POSITION || iSlash > iColon);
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
// Function:	IsRootPath
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsRootPath() const
{
	if (!IsDirectoryPath() || IsEmpty())
		return false;

	if (GetNumDirectories() != 0)
		return false;

	return !IsRelative() || IsVirtualPath();
}

// ----------------------------------------------------------------
// Function:	IsEscaping
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsEscaping() const
{
	if (IsAbsolute() || BeginsWithSlash())
		return true;

	FPath Copy = *this;
	Copy.Normalize();
	return Copy.m_Path.BeginsWith("../", true) || Copy.m_Path == "..";
}

// ----------------------------------------------------------------
// Function:	IsNormalized
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::IsNormalized() const
{
	FPath Copy = *this;
	Copy.Normalize();
	return Copy.m_Path == m_Path;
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
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::operator == (const FPath& Path) const
{
#ifdef F_PATH_CASE_INSENSITIVE
	return m_Path.GetLength() == Path.m_Path.GetLength() && m_Path.CompareCaseInsensitive(Path.m_Path) == 0;
#else
	return m_Path == Path.m_Path;
#endif
}

// ----------------------------------------------------------------
// Function:	operator <
// Description:	N/A
// ----------------------------------------------------------------
bool FPath::operator < (const FPath& Path) const
{
#ifdef F_PATH_CASE_INSENSITIVE
	return m_Path.CompareCaseInsensitive(Path.m_Path) < 0;
#else
	return m_Path < Path.m_Path;
#endif
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	N/A
// ----------------------------------------------------------------
FReader& operator >> (FReader& rReader, FPath& rPath)
{
	return rReader >> rPath.m_Path;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rWriter, const FPath& Path)
{
	return rWriter << Path.m_Path;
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
