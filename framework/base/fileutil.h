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

	namespace NFileUtil
	{
		class CTraverseCallback
		{
		public:
			virtual void OnFile(const CFilePath &ParentDirectory, const char *pName) { }
			virtual void OnDirectory(const CFilePath &ParentDirectory, const char *pName) { }
			virtual void OnLeaveDirectory() { }
		};

		// Functions
		bool Traverse(const CFilePath &Directory, const CString &Wildcards, bool Recursive, CTraverseCallback *);
		bool CopyFile(const CString &SourceFile, const CString &DestFile);
		bool CreateDirectory(const CString &Directory);
	}
}

#endif
