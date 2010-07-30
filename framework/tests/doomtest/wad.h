#ifndef ENGINE_WAD_H
#define ENGINE_WAD_H

#include <framework/base/map.h>
#include <framework/base/file.h>
#include <framework/base/string.h>
#include "world.h"

class DTexture;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		DWad
// Description: Where's All the Data? Right here.
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class DWad
{
	struct LDirectoryEntry
	{
		int32 m_Offset;
		int32 m_Size;
		char m_pName[8];
	};

public:
	bool Open(const FString& Filename);
	void Close();

	FSharedPtr<DWorld> LoadMap(const FString& Name);

	void LoadLump(DWorld* pWorld, int iEntry);
	void LoadLump_Vertices(DWorld* pWorld, int LumpSize);
	void LoadLump_LineDefs(DWorld* pWorld, int LumpSize);
	void LoadLump_LineDefs_Hexen(DWorld* pWorld, int LumpSize);
	void LoadLump_SideDefs(DWorld* pWorld, int LumpSize);
	void LoadLump_Sectors(DWorld* pWorld, int LumpSize);
	void LoadLump_Subsectors(DWorld* pWorld, int LumpSize);
	void LoadLump_Segments(DWorld* pWorld, int LumpSize);
	void LoadLump_Nodes(DWorld* pWorld, int LumpSize);
	void LoadLump_Things(DWorld* pWorld, int LumpSize);

private:
	const LDirectoryEntry* FindEntry(const FString& Name);

	void LoadPlayPal();
	DTexture* LoadFlat(const FString& Name);

private:
	FBlockFileReader m_File;
	FArray<LDirectoryEntry> m_Directory;
	FMap<uint32, DTexture*> m_LoadedTextures;

	FPalette m_PlayPal;

	bool m_bHexen;
};

#endif
