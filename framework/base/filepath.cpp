// ----------------------------------------------------------------
// File: filepath.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/string.h>
#include "filepath.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	CFilePath
// Description: None
// ----------------------------------------------------------------
NFramework::CFilePath::CFilePath(const CString &Path, bool bForcePath)
{
	m_Path = Path;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';
	}
	
	if (bForcePath && !IsPathOnly())
		m_Path += "/";
}

// ----------------------------------------------------------------
// Function:	CFilePath
// Description: None
// ----------------------------------------------------------------
NFramework::CFilePath::CFilePath(const char *pPath, bool bForcePath)
{
	m_Path = pPath;

	for (int i = 0; i < m_Path.GetLength(); i++)
	{
		if (m_Path[i] == '\\')
			m_Path[i] = '/';
	}

	if (bForcePath && !IsPathOnly())
		m_Path += "/";
}

// ----------------------------------------------------------------
// Function:	~CFilePath
// Description: None
// ----------------------------------------------------------------
NFramework::CFilePath::~CFilePath()
{
}

// ----------------------------------------------------------------
// Function:	Concat
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::Concat(const CFilePath &Path)
{
	FW_ASSERT(IsPathOnly());

	if (Path.BeginsWithSlash())
		m_Path.PopBack();

	m_Path += Path;
}

// ----------------------------------------------------------------
// Function:	StripPath
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::StripPath()
{
	int i = m_Path.FindReverse('/');

	if (i != -1)
		m_Path = CString(m_Path.GetPointer() + i + 1);
}

// ----------------------------------------------------------------
// Function:	StripFilename
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::StripFilename()
{
	if (IsPathOnly())
		return;

	int i = m_Path.FindReverse('/');

	if (i >= 0)
	{
		i++;
		while (m_Path.GetLength() > i)
			m_Path.PopBack();
	}
}

// ----------------------------------------------------------------
// Function:	StripExtension
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::StripExtension()
{
	if (IsPathOnly())
		return;

	int i = m_Path.FindReverse('.');

	if (i >= 0)
	{
		while (m_Path.GetLength() > i)
			m_Path.PopBack();
	}
}

// ----------------------------------------------------------------
// Function:	StripLastDirectory
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::StripLastDirectory()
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

// ----------------------------------------------------------------
// Function:	SetFilename
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::SetFilename(const CString &Filename)
{
	FW_ASSERT(Filename.GetLength() > 0);

	if (!IsPathOnly())
		StripFilename();

	m_Path += Filename;
}

// ----------------------------------------------------------------
// Function:	SetExtension
// Description: None
// ----------------------------------------------------------------
void NFramework::CFilePath::SetExtension(const CString &Ext)
{
	FW_ASSERT(Ext.GetLength() > 0 && Ext[0] == '.');

	if (IsPathOnly())
		return;

	StripExtension();

	m_Path += Ext;
}

// ----------------------------------------------------------------
// Function:	GetFilename
// Description: None
// ----------------------------------------------------------------
CString NFramework::CFilePath::GetFilename() const
{
	if (IsPathOnly())
		return "";

	int i0 = m_Path.FindReverse('/');
	int i1 = m_Path.FindReverse('.');

	return m_Path.GetSubString(i0+1, i1);
}

// ----------------------------------------------------------------
// Function:	GetExtension
// Description: None
// ----------------------------------------------------------------
CString NFramework::CFilePath::GetExtension() const
{
	if (IsPathOnly())
		return "";

	int i = m_Path.FindReverse('.');

	if (i == -1)
		return "";

	return CString(m_Path.GetPointer() + i);
}

// ----------------------------------------------------------------
// Function:	GetPath
// Description: None
// ----------------------------------------------------------------
CString NFramework::CFilePath::GetPath() const
{
	int i = m_Path.FindReverse('/');

	if (i == -1)
		return "";

	return m_Path.GetSubString(0, i+1);
}

// ----------------------------------------------------------------
// Function:	IsPathOnly
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFilePath::IsPathOnly() const
{
	return EndsWithSlash() || m_Path.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	BeginsWithSlash
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFilePath::BeginsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetFirst() == '/';
}

// ----------------------------------------------------------------
// Function:	EndsWithSlash
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFilePath::EndsWithSlash() const
{
	return m_Path.GetLength() > 0 && m_Path.GetLast() == '/';
}
