// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: fileutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FILEUTIL
#define FRAMEWORK_FILEUTIL

#include <framework/base/base.h>

namespace NFramework
{
	class CString;
	class CFilePath;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFileUtil
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFileUtil
	{
	public:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTraverseCallback
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTraverseCallback
		{
		public:
			virtual void OnFile(const CFilePath &ParentDirectory, const char *pName) { }
			virtual void OnDirectory(const CFilePath &ParentDirectory, const char *pName) { }
			virtual void OnLeaveDirectory() { }
		};

		// Functions
		static bool Traverse(const CFilePath &Directory, bool bRecursive, CTraverseCallback *);
		static bool FileCopy(const CString &SourceFile, const CString &DestFile);
		static bool FileExist(const CString &Filename);

		static bool DirectoryCreate(const CString &Directory);
		static void DirectorySetCurrent(const CString &Path);
	};
}

#endif
