// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: path.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include "path.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPath::FPath(const FString& Path, bool bForcePath)
{
	m_Path = Path;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';
	}

	if (bForcePath && !IsDirectory())
		m_Path += "/";
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPath::FPath(const char* pPath, bool bForcePath)
{
	m_Path = pPath;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';
	}

	if (bForcePath && !IsDirectory())
		m_Path += "/";
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPath::~FPath()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Concat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::Concat(const FPath& Path)
{
	F_ASSERT(IsDirectory());

	if (Path.BeginsWithSlash())
		m_Path.PopBack();

	m_Path += Path;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StripPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::StripPath()
{
	int i = m_Path.FindReverse('/');

	if (i != -1)
		m_Path = FString(m_Path.GetPtr() + i + 1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StripFilename
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::StripFilename()
{
	if (IsDirectory())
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StripFileExt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::StripFileExt()
{
	if (IsDirectory())
		return;

	int iPoint = m_Path.FindReverse('.');
	int iSlash = m_Path.FindReverse('/');

	if (iPoint >= 0 && iPoint > iSlash)
	{
		while (m_Path.GetLength() > iPoint)
			m_Path.PopBack();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StripLastDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::StripLastDirectory()
{
	int Last = m_Path.FindReverse('/');
	int First = m_Path.FindReverse('/', Last - 1);

	if (Last != -1)
	{
		First++;

		for (int i = First; i <= Last; i++)
			m_Path.RemoveAt(First);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::SetFile(const FString& Filename)
{
	F_ASSERT(Filename.GetLength() > 0);

	if (!IsDirectory())
		StripFilename();

	m_Path += Filename;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFileExt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPath::SetFileExt(const FString& Ext)
{
	F_ASSERT(Ext.GetLength() > 0);

	if (IsDirectory())
		return;

	StripFileExt();

	if (Ext.GetLength() > 0 && Ext[0] != '.')
		m_Path += ".";

	m_Path += Ext;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FPath::GetFile() const
{
	if (IsDirectory())
		return "";

	int i0 = m_Path.FindReverse('/');
	int i1 = m_Path.GetLength();

	return m_Path.GetSubString(i0+1, i1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFileNoExt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FPath::GetFileNoExt() const
{
	if (IsDirectory())
		return "";

	int i0 = m_Path.FindReverse('/');
	int i1 = m_Path.FindReverse('.');

	return m_Path.GetSubString(i0+1, i1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetExtension
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FPath::GetExtension() const
{
	if (IsDirectory())
		return "";

	int Pos = m_Path.FindReverse('.');
	if (Pos == -1)
		return "";

	return FString(m_Path.GetPtr() + Pos + 1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FPath::GetPath() const
{
	int i = m_Path.FindReverse('/');

	if (i == -1)
		return "";

	return m_Path.GetSubString(0, i+1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPath::IsFile() const
{
	return !IsDirectory();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPath::IsDirectory() const
{
	return EndsWithSlash() || m_Path.IsEmpty();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BeginsWithSlash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPath::BeginsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetFirst() == '/';
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EndsWithSlash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPath::EndsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetLast() == '/';
}
