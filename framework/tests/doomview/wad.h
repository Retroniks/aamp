#ifndef ENGINE_WAD_H
#define ENGINE_WAD_H

#include <framework/base/stream/file.h>
#include <framework/base/containers/map.h>
#include <framework/base/containers/string.h>
#include "world.h"

class DTexture;
struct DWad_TextureDef;

// ----------------------------------------------------------------
// Class:		DWad
// Description: Where's All the Data? Right here.
// ----------------------------------------------------------------
class DWad
{
	struct LDirectoryEntry
	{
		int32 m_Offset;
		int32 m_Size;
		char m_pName[8];
	};

public:
	DWad() { }
	~DWad() { Close(); }

	bool Open(const FString& Filename);
	void Close();

	FSharedPtr<DWorld> LoadMap(const FString& Name);

	const FPaletteSP& GetPlayPal() const { return m_PlayPal; }
	const DColorMap* GetColorMap() const { return &m_ColorMap; }
	const DTexture* GetLoadedTexture(const FString& Name) const;

private:
	const LDirectoryEntry* FindEntry(const FString& Name);

	void LoadPlayPal();
	void LoadColorMap();
	void LoadTextureDef(const char* pLumpName);
	void LoadPicture(const FString& Name, FBitmap&);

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

	DTexture* LoadFlat(const FString& Name);
	DTexture* LoadWall(const FString& Name);

private:
	FBlockFileReader m_File;
	FArray<LDirectoryEntry> m_Directory;

	FMap<uint32, DTexture*> m_LoadedTextures;
	FMap<uint32, DWad_TextureDef*> m_TextureDefs;

	FPaletteSP m_PlayPal;
	DColorMap m_ColorMap;

	bool m_bHexen;
};

#endif
