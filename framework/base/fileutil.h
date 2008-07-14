// ----------------------------------------------------------------
// File: fileutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FILEUTIL
#define FRAMEWORK_FILEUTIL

#include <framework/base/base.h>

namespace NFramework
{
	class CString;
	class CFilePath;

	// File traverser
	class CFileTraverser
	{
	public:
		bool Traverse(const CFilePath &Directory, const CString &Wildcards, bool Recursive);

		virtual void OnFile(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnDirectory(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnLeaveDirectory() { }
	};

	namespace NFileUtil
	{
		// Functions
		bool CopyFile(const CString &SourceFile, const CString &DestFile);
		bool CreateDirectory(const CString &Directory);
	}
}

#endif
