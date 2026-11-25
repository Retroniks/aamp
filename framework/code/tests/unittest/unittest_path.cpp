// ----------------------------------------------------------------
// File: unittest_path.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/container/hashset.h>
#include <framework/base/container/path.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/text/globpattern.h>
#include <framework/base/types/guid.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestPath_CopyMove
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_CopyMove()
{
	// Make random path string
	FPath Path;
	{
		const int Length = 1024;

		FRandom Random;
		FString Str;
		Str.SetLength(Length);
		for (int i = 0; i < Length; i++)
			Str[i] = (char)(' ' + Random.RandomUInt32() % 95);

		Path = FPath::ConstructAuto(Str);
	}

	// Copy construct
	FPath Path2 = Path;
	if (Path.GetPosixString().IsEmpty())
		return __LINE__;

	// Move construct
	FPath Path3 = FMove(Path);
	if (Path.GetPosixString().IsNonEmpty())
		return __LINE__;

	// Move assign
	Path2 = FMove(Path3);
	if (Path3.GetPosixString().IsNonEmpty())
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Serialize
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Serialize()
{
	const FPath Paths[] =
	{
		FPath::ConstructFilename("dir/file.txt"),
		FPath::ConstructDirectory("dir/subdir"),
		FPath::ConstructFilename("data:/models/test.umodel"),
		FPath::ConstructFilename("./dir/../file.txt")
	};

	FMemoryWriter PathWriter;
	for (const FPath& Path : Paths)
		PathWriter << Path;

	FMemoryReader Reader(PathWriter);
	for (const FPath& Path : Paths)
	{
		FPath ReadPath;
		Reader >> ReadPath;
		if (ReadPath != Path)
			return __LINE__;
	}

	FMemoryWriter StringWriter;
	for (const FPath& Path : Paths)
		StringWriter << Path.GetPosixString();

	if (PathWriter.GetSize() != StringWriter.GetSize())
		return __LINE__;
	if (FMemory::Compare(PathWriter.GetPtr(), StringWriter.GetPtr(), PathWriter.GetSize()) != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Construction
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Construction()
{
	// Test ConstructAuto, ConstructFilename, ConstructDirectory
	{
		FPath PathAuto = FPath::ConstructAuto("test/path/file.txt");
		if (PathAuto.IsEmpty())
			return __LINE__;

		FPath PathFile = FPath::ConstructFilename("file.txt");
		if (PathFile.IsEmpty())
			return __LINE__;

		FPath PathDir = FPath::ConstructDirectory("test/dir/");
		if (PathDir.IsEmpty())
			return __LINE__;
	}

	// Test Clear
	{
		FPath Path = FPath::ConstructAuto("test/path");
		Path.Clear();
		if (!Path.IsEmpty())
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Normalize
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Normalize()
{
	FPath Path = FPath::ConstructAuto("./dir1/../dir2/../dir3/./dir4/../../././file.txt");
	Path.Normalize();
	FString PathString = Path.GetPosixString();
	if (PathString != "file.txt")
		return __LINE__;
	if (PathString.Find("dir2") != F_STRING_INVALID_POSITION)
		return __LINE__;
	if (PathString.Find("/./") != F_STRING_INVALID_POSITION)
		return __LINE__;
	if (PathString.Find("dir4") != F_STRING_INVALID_POSITION)
		return __LINE__;

	Path = FPath::ConstructAuto(".././dir1/dir2/../");
	Path.Normalize();
	PathString = Path.GetPosixString();
	if (PathString != "../dir1/")
		return __LINE__;

	// Path ending with .. and no trailing slash
	Path = FPath::ConstructAuto("foo/bar/..");
	Path.Normalize();
	if (Path.GetPosixString() != "foo/")
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_NormalizedConstruction
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_NormalizedConstruction()
{
	const FPath Original = FPath::ConstructFilename("./root/dir/../file.txt");
	const FPath Normalized = Original.GetNormalized();
	if (Original.GetPosixString() != "./root/dir/../file.txt")
		return __LINE__;
	if (Normalized.GetPosixString() != "root/file.txt")
		return __LINE__;

	const FPath AutoPath = FPath::ConstructNormalizedAuto("./root/dir/../file.txt");
	if (AutoPath.GetPosixString() != "root/file.txt")
		return __LINE__;

	const FPath Filename = FPath::ConstructNormalizedFilename("./root/dir/../file.txt");
	if (Filename.GetPosixString() != "root/file.txt" || !Filename.IsFilePath())
		return __LINE__;

	const FPath Directory = FPath::ConstructNormalizedDirectory("./root/dir/../");
	if (Directory.GetPosixString() != "root/" || !Directory.IsDirectoryPath())
		return __LINE__;

	const FPath Unresolved = FPath::ConstructFilename("./root/dir/../file.txt");
	if (Unresolved.IsNormalized())
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Modification
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Modification()
{
	// Test Concatenate
	{
		FPath Path1 = FPath::ConstructDirectory("dir1/dir2");
		FPath Path2 = FPath::ConstructFilename("dir3/file.txt");
		Path1.Concatenate(Path2);
		FString PathStr = Path1.GetPosixString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir2")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test Replace
	{
		FPath Path = FPath::ConstructFilename("old/path/to/file.txt");
		FPath OldPath = FPath::ConstructDirectory("old/path");
		FPath NewPath = FPath::ConstructDirectory("new/location");
		bool bReplaced = Path.Replace(OldPath, NewPath);
		if (!bReplaced)
			return __LINE__;
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString("new/location")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("old/path")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test MakeLowerCase
	{
		FPath Path = FPath::ConstructFilename("TEST/PATH/FILE.TXT");
		Path.MakeLowerCase();
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString("TEST")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("test")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test PopDirectory
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		int InitialDirs = Path.GetNumDirectories();
		Path.PopDirectory();
		int AfterDirs = Path.GetNumDirectories();
		if (AfterDirs != InitialDirs - 1)
			return __LINE__;
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test StripDirectories
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/file.txt");
		Path.StripDirectories();
		if (Path.GetPosixString() != "file.txt")
			return __LINE__;
	}

	// Test StripFilename
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/file.txt");
		Path.StripFilename();
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString("file.txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test StripFileExtension
	{
		FPath Path = FPath::ConstructFilename("test/file.txt");
		Path.StripFileExtension();
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString(".txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test SetFilename
	{
		FPath Path = FPath::ConstructFilename("test/oldfile.txt");
		Path.SetFilename("newfile.dat");
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString("newfile.dat")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("oldfile")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test SetFileExtension
	{
		FPath Path = FPath::ConstructFilename("test/file.txt");
		Path.SetFileExtension("dat");
		FString PathStr = Path.GetPosixString();
		if (PathStr.Find(FString(".dat")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString(".txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_DiskOps
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_DiskOps()
{
	FGuid64 Guid;
	Guid.Generate();
	const FString Root = FString("test_path_") + Guid.GetStringValue();
	FPath DirPath = FPath::ConstructDirectory(Root + "/subdir/");
	bool bCreated = DirPath.CreateDirectoriesOnDisk();
	bool bExists = FFileSystem::DirectoryExists(DirPath.GetPosixString());
	FFileSystem::DeleteDirectory(Root + "/subdir/");
	FFileSystem::DeleteDirectory(Root + "/");
	if (!bCreated)
		return __LINE__;
	if (!bExists)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_GetAbsolute
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_GetAbsolute()
{
	// Relative path - root + path
	{
		FPath Root = FPath::ConstructDirectory("root/");
		FPath Path = FPath::ConstructFilename("sub/file.txt");
		FPath Abs = Path.GetAbsolute(Root);
		if (Abs.GetPosixString() != "root/sub/file.txt")
			return __LINE__;
	}

	// Already absolute - returns self unchanged
	{
#ifdef F_PLATFORM_WINDOWS
		FPath Root = FPath::ConstructDirectory("C:/root/");
		FPath Path = FPath::ConstructFilename("C:/other/file.txt");
		FPath Abs = Path.GetAbsolute(Root);
		if (Abs.GetPosixString() != "C:/other/file.txt")
			return __LINE__;
#else
		FPath Root = FPath::ConstructDirectory("/root/");
		FPath Path = FPath::ConstructFilename("/other/file.txt");
		FPath Abs = Path.GetAbsolute(Root);
		if (Abs.GetPosixString() != "/other/file.txt")
			return __LINE__;
#endif
	}

	// Relative directory path - root + directory
	{
		FPath Root = FPath::ConstructDirectory("root/");
		FPath Path = FPath::ConstructDirectory("sub/");
		FPath Abs = Path.GetAbsolute(Root);
		if (Abs.GetPosixString() != "root/sub/")
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_GetRelative
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_GetRelative()
{
	// Same directory - result is just the filename
	{
		FPath Base = FPath::ConstructDirectory("root/dir/");
		FPath Target = FPath::ConstructFilename("root/dir/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "file.txt")
			return __LINE__;
	}

	// Target is deeper than base - path downward only
	{
		FPath Base = FPath::ConstructDirectory("root/");
		FPath Target = FPath::ConstructFilename("root/sub/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "sub/file.txt")
			return __LINE__;
	}

	// Target is in a sibling branch - one ../ then the other branch
	{
		FPath Base = FPath::ConstructDirectory("root/a/");
		FPath Target = FPath::ConstructFilename("root/b/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "../b/file.txt")
			return __LINE__;
	}

	// Base is deeper than target - multiple ../
	{
		FPath Base = FPath::ConstructDirectory("root/a/b/");
		FPath Target = FPath::ConstructFilename("root/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "../../file.txt")
			return __LINE__;
	}

	// Target is the base directory itself - empty result
	{
		FPath Base = FPath::ConstructDirectory("root/dir/");
		FPath Target = FPath::ConstructDirectory("root/dir/");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "")
			return __LINE__;
	}

#ifdef F_PLATFORM_WINDOWS
	// Case-insensitive common prefix matching on Windows
	{
		FPath Base = FPath::ConstructDirectory("Root/Dir/");
		FPath Target = FPath::ConstructFilename("root/dir/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "file.txt")
			return __LINE__;
	}

	// Different Windows drives - cannot relativize, returns original path
	{
		FPath Base = FPath::ConstructDirectory("C:/foo/bar/");
		FPath Target = FPath::ConstructFilename("D:/other/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "D:/other/file.txt")
			return __LINE__;
	}

	// Same Windows drive - relativizes normally
	{
		FPath Base = FPath::ConstructDirectory("C:/foo/");
		FPath Target = FPath::ConstructFilename("C:/bar/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "../bar/file.txt")
			return __LINE__;
	}
#else
	// Case-sensitive - different case means no common prefix
	{
		FPath Base = FPath::ConstructDirectory("Root/Dir/");
		FPath Target = FPath::ConstructFilename("root/dir/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "../../root/dir/file.txt")
			return __LINE__;
	}
#endif

	// Different UNC roots - cannot relativize, returns original path
	{
		FPath Base = FPath::ConstructDirectory("//server1/share/dir/");
		FPath Target = FPath::ConstructFilename("//server2/share/dir/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "//server2/share/dir/file.txt")
			return __LINE__;
	}

	// Same UNC root - relativizes normally
	{
		FPath Base = FPath::ConstructDirectory("//server/share/a/");
		FPath Target = FPath::ConstructFilename("//server/share/b/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "../b/file.txt")
			return __LINE__;
	}

	// Base is a file path - the filename portion is ignored, relative to its directory
	{
		FPath Base = FPath::ConstructFilename("root/dir/other.txt");
		FPath Target = FPath::ConstructFilename("root/dir/file.txt");
		FPath Rel = Target.GetRelative(Base);
		if (Rel.GetPosixString() != "file.txt")
			return __LINE__;
	}

	// Precondition: both inputs must be pre-normalized (no . or .. in paths)
	// Use Normalize() before calling GetRelative when paths may contain . or ..
	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Getters
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Getters()
{
	// Test GetFilename
	{
		FPath Path = FPath::ConstructFilename("test/path/file.txt");
		FPath Filename = Path.GetFilename();
		if (Filename.GetPosixString() != "file.txt")
			return __LINE__;
	}

	// Test GetDirectories
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		FPath Dirs = Path.GetDirectories();
		FString DirsStr = Dirs.GetPosixString();
		if (DirsStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (DirsStr.Find(FString("dir2")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (DirsStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test GetTail
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		FPath Tail = Path.GetTail(2);
		FString TailStr = Tail.GetPosixString();
		if (TailStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (TailStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (TailStr.Find(FString("dir1")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test GetDrive
	{
	#ifdef F_PLATFORM_WINDOWS
		// Windows absolute path yields drive root
		FPath Path = FPath::ConstructFilename("C:/dir/file.txt");
		FPath Drive = Path.GetDrive();
		if (Drive != FPath::ConstructDirectory("C:/"))
			return __LINE__;

		// Uppercase normalization
		FPath PathLower = FPath::ConstructFilename("c:/dir/file.txt");
		FPath DriveLower = PathLower.GetDrive();
		if (DriveLower != FPath::ConstructDirectory("C:/"))
			return __LINE__;

		// Drive-only path yields itself
		FPath DriveOnly = FPath::ConstructDirectory("D:/");
		if (DriveOnly.GetDrive() != DriveOnly)
			return __LINE__;

		// UNC path yields empty
		FPath UNC = FPath::ConstructDirectory("//server/share/");
		if (!UNC.GetDrive().IsEmpty())
			return __LINE__;
	#else
		FPath Path = FPath::ConstructFilename("/dir/file.txt");
		if (Path.GetDrive() != FPath::ConstructDirectory("/"))
			return __LINE__;
	#endif
	}

	// Test GetFileExtension
	{
		FPath Path = FPath::ConstructFilename("test/path/file.txt");
		FString Ext = Path.GetFileExtension();
		if (Ext != "txt")
			return __LINE__;

		// Dot in directory component only - no extension in filename
		FPath PathNoExt = FPath::ConstructFilename("dir.v2/file");
		Ext = PathNoExt.GetFileExtension();
		if (Ext != "")
			return __LINE__;
	}

	// Test GetPosixString
	{
		FPath Path = FPath::ConstructAuto("test/path/file.txt");
		if (Path.GetPosixString().IsEmpty())
			return __LINE__;
		if (Path.GetPosixString().Find('\\') != F_STRING_INVALID_POSITION)
			return __LINE__;

		const FStringView View = Path.GetPosixStringView();
		if (View != Path.GetPosixString())
			return __LINE__;
		if (View.GetPtr() != Path.GetPtr() || View.GetLength() != Path.GetLength())
			return __LINE__;

		const FPath EmptyPath;
		if (EmptyPath.GetPosixStringView().IsNonEmpty())
			return __LINE__;
	}

	// Test GetWindowsString
	{
		// Forward slashes are converted to backslashes
		FPath Path = FPath::ConstructFilename("dir/sub/file.txt");
		FString WinStr = Path.GetWindowsString();
		if (WinStr != "dir\\sub\\file.txt")
			return __LINE__;

		// Network path - both leading slashes become backslashes
		FPath NetworkPath = FPath::ConstructDirectory("//server/share/dir/");
		WinStr = NetworkPath.GetWindowsString();
		if (WinStr != "\\\\server\\share\\dir\\")
			return __LINE__;

		// Empty path - stays empty
		FPath EmptyPath;
		if (EmptyPath.GetWindowsString() != "")
			return __LINE__;
	}

	// Test GetFileExtensionPtr
	{
		FPath Path = FPath::ConstructFilename("test/path/file.txt");
		const char* ExtPtr = Path.GetFileExtensionPtr();
		if (FStringTools::Compare(ExtPtr, "txt") != 0)
			return __LINE__;

		// Dot in directory component only - no extension in filename
		FPath PathNoExt = FPath::ConstructFilename("dir.v2/file");
		ExtPtr = PathNoExt.GetFileExtensionPtr();
		if (FStringTools::Compare(ExtPtr, "") != 0)
			return __LINE__;
	}

	// Test GetFilenameWithoutExtension
	{
		FPath Path = FPath::ConstructFilename("test/path/file.txt");
		FString Name = Path.GetFilenameWithoutExtension();
		if (Name != "file")
			return __LINE__;

		// Dot in directory component, no extension in filename
		FPath PathDotDir = FPath::ConstructFilename("dir.v2/file");
		Name = PathDotDir.GetFilenameWithoutExtension();
		if (Name != "file")
			return __LINE__;

		// No extension at all
		FPath PathNoExt = FPath::ConstructFilename("dir/file");
		Name = PathNoExt.GetFilenameWithoutExtension();
		if (Name != "file")
			return __LINE__;
	}

	// Test GetNumDirectories
	{
		// Basic relative file path
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		if (Path.GetNumDirectories() != 3)
			return __LINE__;

		// Directory path - trailing slash counts
		FPath DirPath = FPath::ConstructDirectory("dir1/dir2/dir3/");
		if (DirPath.GetNumDirectories() != 3)
			return __LINE__;

		// No directories
		FPath FilePath = FPath::ConstructFilename("file.txt");
		if (FilePath.GetNumDirectories() != 0)
			return __LINE__;

		// Empty path
		FPath EmptyPath;
		if (EmptyPath.GetNumDirectories() != 0)
			return __LINE__;

#ifdef F_PLATFORM_WINDOWS
		// Windows absolute path - C:/ slash must not be counted
		FPath WinPath = FPath::ConstructFilename("C:/dir1/dir2/file.txt");
		if (WinPath.GetNumDirectories() != 2)
			return __LINE__;
#endif
	}

	// Test GetPtr
	{
		FPath Path = FPath::ConstructAuto("test/path/file.txt");
		if (Path.GetPtr() == nullptr)
			return __LINE__;
	}

	// Test GetLength
	{
		FPath Path = FPath::ConstructAuto("test/path");
		if (Path.GetLength() != Path.GetPosixString().GetLength())
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Predicates
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Predicates()
{
	// Test IsEmpty
	{
		FPath Path = FPath::ConstructAuto("test/path/file.txt");
		if (Path.IsEmpty())
			return __LINE__;
		FPath EmptyPath;
		if (!EmptyPath.IsEmpty())
			return __LINE__;
	}

	// Test IsRelative
	{
		FPath RelPath = FPath::ConstructAuto("relative/path");
		if (!RelPath.IsRelative())
			return __LINE__;
	}

	// Test IsAbsolute
	{
		FPath RelPath = FPath::ConstructAuto("relative/path");
		if (RelPath.IsAbsolute())
			return __LINE__;
	}

	// Test IsFilePath
	{
		FPath FilePath = FPath::ConstructFilename("test/file.txt");
		if (!FilePath.IsFilePath())
			return __LINE__;

		FPath FilePath2 = FPath::ConstructAuto("test/file.txt");
		if (!FilePath2.IsFilePath())
			return __LINE__;
	}

	// Test IsDirectoryPath
	{
		FPath DirPath = FPath::ConstructDirectory("test/dir/");
		if (!DirPath.IsDirectoryPath())
			return __LINE__;

		FPath DirPath2 = FPath::ConstructAuto("test/dir/");
		if (!DirPath2.IsDirectoryPath())
			return __LINE__;
	}

	// Test IsNetworkPath
	{
		FPath NetworkPath = FPath::ConstructDirectory("//server/share/");
		if (!NetworkPath.IsNetworkPath())
			return __LINE__;

		FPath LocalPath = FPath::ConstructFilename("local/file.txt");
		if (LocalPath.IsNetworkPath())
			return __LINE__;
	}

	// Test IsVirtualPath
	{
		if (!FPath::ConstructFilename("data:/worlds/whitebox.uworld").IsVirtualPath())
			return __LINE__;
		if (!FPath::ConstructFilename("generated:/models/whitebox.umesh").IsVirtualPath())
			return __LINE__;
		if (!FPath::ConstructFilename("data:worlds/whitebox.uworld").IsVirtualPath())
			return __LINE__;
		if (FPath::ConstructFilename("C:/foo/bar").IsVirtualPath())
			return __LINE__;
		if (FPath::ConstructFilename("build/worlds/whitebox.upackage").IsVirtualPath())
			return __LINE__;
		if (FPath::ConstructFilename("dir/data:/file.txt").IsVirtualPath())
			return __LINE__;
		if (FPath::ConstructFilename("x:/file.txt").IsVirtualPath())
			return __LINE__;
	}

	// Test IsRootPath
	{
		// POSIX root
		if (!FPath::ConstructDirectory("/").IsRootPath())
			return __LINE__;

		// Virtual scheme roots
		if (!FPath::ConstructDirectory("data:/").IsRootPath())
			return __LINE__;
		if (!FPath::ConstructDirectory("generated:/").IsRootPath())
			return __LINE__;

#ifdef F_PLATFORM_WINDOWS
		// Windows drive root
		if (!FPath::ConstructDirectory("C:/").IsRootPath())
			return __LINE__;

		// Windows drive with a subdirectory is not a root
		if (FPath::ConstructDirectory("C:/dir/").IsRootPath())
			return __LINE__;
#endif

		// Virtual scheme with a subdirectory is not a root
		if (FPath::ConstructDirectory("data:/worlds/").IsRootPath())
			return __LINE__;

		// Plain relative directory is not a root
		if (FPath::ConstructDirectory("dir/").IsRootPath())
			return __LINE__;

		// UNC share is not a root
		if (FPath::ConstructDirectory("//server/share/").IsRootPath())
			return __LINE__;

		// File paths are never roots
		if (FPath::ConstructFilename("file.txt").IsRootPath())
			return __LINE__;

		// Empty path is not a root
		FPath EmptyPath;
		if (EmptyPath.IsRootPath())
			return __LINE__;
	}

	// Test IsEscaping
	{
		// Normal relative path - stays within cwd
		if (FPath::ConstructFilename("foo/bar").IsEscaping())
			return __LINE__;

		// Empty path - does not escape
		if (FPath::ConstructAuto("").IsEscaping())
			return __LINE__;

		// Starts with .. - escapes
		if (!FPath::ConstructFilename("../foo").IsEscaping())
			return __LINE__;

		// Enough ../ after normalization to escape - "foo/../../../bar" -> "../../bar"
		if (!FPath::ConstructFilename("foo/../../../bar").IsEscaping())
			return __LINE__;

		// Two levels up, one level down - still escapes
		if (!FPath::ConstructFilename("foo/../../bar").IsEscaping())
			return __LINE__;

		// One level up then back down - stays within cwd
		if (FPath::ConstructFilename("foo/../bar").IsEscaping())
			return __LINE__;

		// Starts with / - absolute, escapes
		if (!FPath::ConstructFilename("/foo").IsEscaping())
			return __LINE__;

		// UNC / network path - absolute, escapes
		if (!FPath::ConstructDirectory("//server/share/").IsEscaping())
			return __LINE__;

#ifdef F_PLATFORM_WINDOWS
		// Windows absolute drive path - escapes
		if (!FPath::ConstructFilename("C:/foo/bar").IsEscaping())
			return __LINE__;
#endif
	}

	// Test IsNormalized
	{
		// Clean path - normalized
		if (!FPath::ConstructFilename("dir/file.txt").IsNormalized())
			return __LINE__;

		// Empty path - normalized
		if (!FPath::ConstructAuto("").IsNormalized())
			return __LINE__;

		// Leading ../ cannot be resolved further - normalized
		if (!FPath::ConstructFilename("../dir/file.txt").IsNormalized())
			return __LINE__;

		// Multiple leading ../ - normalized
		if (!FPath::ConstructDirectory("../../dir/").IsNormalized())
			return __LINE__;

		// Network path - normalized
		if (!FPath::ConstructDirectory("//server/share/").IsNormalized())
			return __LINE__;

		// Starts with ./ - not normalized
		if (FPath::ConstructAuto("./dir/file.txt").IsNormalized())
			return __LINE__;

		// Contains /../ that can be resolved - not normalized
		if (FPath::ConstructFilename("dir/../file.txt").IsNormalized())
			return __LINE__;

		// Contains /./ - not normalized
		if (FPath::ConstructFilename("dir/./file.txt").IsNormalized())
			return __LINE__;

		// Ends with /.. that can be resolved - not normalized
		if (FPath::ConstructAuto("dir/subdir/..").IsNormalized())
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_Operators
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_Operators()
{
	// Test operator const FString&
	{
		FPath Path = FPath::ConstructAuto("test/path");
		const FString& Str = Path;
		if (Str.IsEmpty())
			return __LINE__;
		if (Str != Path.GetPosixString())
			return __LINE__;
	}

	// Test operator = (copy)
	{
		FPath Path1 = FPath::ConstructAuto("test/path");
		FPath Path2;
		Path2 = Path1;
		if (Path2.GetPosixString() != Path1.GetPosixString())
			return __LINE__;
	}

	// Test operator = (move)
	{
		// Use a string longer than the SSO buffer (128 bytes) so the source is emptied after move
		FPath Path1 = FPath::ConstructFilename("dir/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/file.txt");
		const FString Expected = Path1.GetPosixString();
		FPath Path2;
		Path2 = FMove(Path1);
		if (Path2.GetPosixString() != Expected)
			return __LINE__;
		if (Path1.GetPosixString().IsNonEmpty())
			return __LINE__;
	}

	// Test operator +=
	{
		FPath Path1 = FPath::ConstructDirectory("dir1");
		FPath Path2 = FPath::ConstructFilename("file.txt");
		Path1 += Path2;
		FString PathStr = Path1.GetPosixString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test operator +
	{
		FPath Path1 = FPath::ConstructDirectory("dir1");
		FPath Path2 = FPath::ConstructFilename("file.txt");
		FPath Path3 = Path1 + Path2;
		FString PathStr = Path3.GetPosixString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test operator ==, !=
	{
		FPath Path1 = FPath::ConstructAuto("test/path");
		FPath Path2 = FPath::ConstructAuto("test/path");
		FPath Path3 = FPath::ConstructAuto("other/path");

		if (!(Path1 == Path2))
			return __LINE__;
		if (Path1 != Path2)
			return __LINE__;
		if (Path1 == Path3)
			return __LINE__;
		if (!(Path1 != Path3))
			return __LINE__;
	}

	// Test case in operator ==, GetHash and FHashSet
	{
		const FPath Upper = FPath::ConstructFilename("D:/Songs/Song.mod");
		const FPath Lower = FPath::ConstructFilename("d:/songs/song.mod");
#ifdef F_PATH_CASE_INSENSITIVE
		if (Upper != Lower)
			return __LINE__;
		if (Upper.GetHash() != Lower.GetHash())
			return __LINE__;
#else
		if (Upper == Lower)
			return __LINE__;
#endif

		FHashSet<FPath> Set;
		Set.Insert(Upper);
		if (Set.Exists(Lower) != (Upper == Lower))
			return __LINE__;
		if (!Set.Exists(Upper))
			return __LINE__;
	}

	// Test operator <, >
	{
		FPath Path1 = FPath::ConstructAuto("aaa/file.txt");
		FPath Path2 = FPath::ConstructAuto("bbb/file.txt");
		if (!(Path1 < Path2))
			return __LINE__;
		if (!(Path2 > Path1))
			return __LINE__;
		if (Path1 > Path2)
			return __LINE__;
		if (Path2 < Path1)
			return __LINE__;
	}

	// Test case in operator <, >
	{
		const FPath Upper = FPath::ConstructAuto("B/file.txt");
		const FPath Lower = FPath::ConstructAuto("a/file.txt");
		const FPath Same = FPath::ConstructAuto("b/FILE.txt");
#ifdef F_PATH_CASE_INSENSITIVE
		if (!(Lower < Upper))
			return __LINE__;
		if (Upper < Same || Same < Upper || Upper > Same || Same > Upper)
			return __LINE__;
#else
		if (!(Upper < Lower))
			return __LINE__;
		if (!(Upper < Same))
			return __LINE__;
#endif
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestPath_GlobPattern
// Description:	N/A
// ----------------------------------------------------------------
static int TestPath_GlobPattern()
{
	const FPath NestedPath = FPath::ConstructFilename("a/B/x.MOD");

	// Test case sensitive matching
	{
		FGlobPattern Pattern;
		Pattern.Compile("**.mod");
		if (!Pattern.RequiresRecursiveWalk())
			return __LINE__;
		if (Pattern.MatchPath(NestedPath))
			return __LINE__;
		if (!Pattern.MatchPath(FPath::ConstructFilename("a/B/x.mod")))
			return __LINE__;
	}

	// Test case insensitive matching
	{
		FGlobPattern Pattern;
		Pattern.CompileCaseInsensitive("A/b/*.mod");
		if (!Pattern.MatchPath(NestedPath))
			return __LINE__;
		if (Pattern.MatchPath(FPath::ConstructFilename("a/x.mod")))
			return __LINE__;
	}

	// Test that a single star does not cross directories
	{
		FGlobPattern Pattern;
		Pattern.CompileCaseInsensitive("*.mod");
		if (Pattern.RequiresRecursiveWalk())
			return __LINE__;
		if (Pattern.MatchPath(NestedPath))
			return __LINE__;
		if (!Pattern.MatchPath(FPath::ConstructFilename("x.MOD")))
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FPath
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FPath()
{
	int Result = 0;
	if ((Result = TestPath_CopyMove()) != 0) return Result;
	if ((Result = TestPath_Serialize()) != 0) return Result;
	if ((Result = TestPath_Construction()) != 0) return Result;
	if ((Result = TestPath_Normalize()) != 0) return Result;
	if ((Result = TestPath_NormalizedConstruction()) != 0) return Result;
	if ((Result = TestPath_Modification()) != 0) return Result;
	if ((Result = TestPath_DiskOps()) != 0) return Result;
	if ((Result = TestPath_GetAbsolute()) != 0) return Result;
	if ((Result = TestPath_GetRelative()) != 0) return Result;
	if ((Result = TestPath_Getters()) != 0) return Result;
	if ((Result = TestPath_Predicates()) != 0) return Result;
	if ((Result = TestPath_Operators()) != 0) return Result;
	if ((Result = TestPath_GlobPattern()) != 0) return Result;
	return 0;
}
F_UNITTEST_REGISTER("FPath", nullptr, FUnitTest_FPath);
