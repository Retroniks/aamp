#pragma once

#include <framework/base/stream/file.h>
#include <framework/base/containers/map.h>
#include <framework/base/containers/sharedptr.h>

struct PAKHeader
{
	char m_Magic[4];
	uint32 m_DirectoryOffset;
	uint32 m_DirectoryLength;
};

struct PAKFile
{
	char m_Filename[56];
	uint32 m_Offset;
	uint32 m_Length;
};

class PAK
{
	struct LFile
	{
		uint32 m_Offset;
		uint32 m_Length;
	};

public:
	bool Open(const FString&);
	void Close();

	bool GetFile(const FString& Filename, FSharedPtr<FInputStream>& rStream);

private:
	FBlockFileReader m_SourceFile;
	FMap<uint32, LFile> m_Directory;
};
