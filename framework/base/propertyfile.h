// ----------------------------------------------------------------
// File: propertyfile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PROPERTYFILE
#define FRAMEWORK_PROPERTYFILE

#include <framework/base/vector.h>
#include <framework/base/string.h>
#include <framework/base/propertycontainer.h>
#include <framework/math/vector3.h>

/*
File:
	Blocks


Blocks:
	Block | Block, Blocks | NULL


Block:
	name <value0> <valueN>

or
	
	name <value0> <valueN>
	{
		Blocks
	}
or
	name
	{
		Blocks
	}

*/

namespace NFramework
{
	class CPropertyFile;	
	class CInputStream;

	//
	// Node
	//
	class CSMLProperty
	{
		friend class CPropertyFile;

	public:
		CSMLProperty(const CString &);
		~CSMLProperty();

		bool				Equals(const char *pName, int Args) const;

		const CString&		FindValue(const CString &)			const;
		const CSMLProperty&	FindProperty(const CString &)		const;

		int					GetNumValues()						const	{ return m_Values.GetLength(); }
		int					GetNumProperties()					const	{ return m_Properties.GetLength(); }

		const CString&		GetStringValue()					const	{ return m_Values[0]; }
		bool				GetBoolValue()						const	{ return m_Values[0].GetBool(); }
		int					GetIntValue()						const	{ return m_Values[0].GetInt(); }
		fp32				GetFloatValue()						const	{ return m_Values[0].GetFloat(); }
		vec3				GetVec3Value()						const	{ return vec3(m_Values[0].GetFloat(), m_Values[1].GetFloat(), m_Values[2].GetFloat()); }

		const CString&		GetName()							const	{ return m_Name; }
		const CString&		GetValue(int i)						const	{ return m_Values[i]; }
		const CSMLProperty&	GetProperty(int i)					const	{ return *m_Properties[i]; }

	private:
		CString m_Name;
		TVector<CString> m_Values;
		TVector<CSMLProperty*> m_Properties;
	};

	//
	// Simple Markup Language
	//
	class CPropertyFile : public CSMLProperty
	{
		enum
		{
			TOKEN_IDENTIFIER	= 1,
			TOKEN_STRING		= 2,
			TOKEN_BEGIN			= 4,
			TOKEN_END			= 8
		};

	public:
		CPropertyFile() : CSMLProperty("root") { }
		~CPropertyFile();

		bool Read(CInputStream &);
		bool Read(const CString &Filename);

		bool Write(COutputStream &, const CPropertyContainer &);		// Writes a binary property file
		bool Write(COutputStream &, const CStringPropertyContainer &);	// Writes a readable text property file

	private:
		void ReportError(const CString &);
		int GetToken(CInputStream &, CString &);

		uint32 m_CurrentLine;
	};

}

#endif
