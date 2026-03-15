#pragma once

#include <framework/base/io/filestream.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/sharedptr.h>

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

	bool GetFile(const FString& Filename, FSharedPtr<FReader>& rStream);

private:
	FBlockFileReader m_SourceFile;
	FFlatMap<uint32, LFile> m_Directory;
};
