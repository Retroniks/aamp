#include <framework/base/hash.h>
#include "wad.h"

const int DWAD_MAXPATCHES = 64;

struct DStr8
{
	char m_Data[8];

	operator FString()
	{
		// Not built for speed, but laziness
		FString Str;
		Str.Reserve(8);

		for (int i = 0; m_Data[i] && i < 8; i++)
			Str += m_Data[i];

		return Str;
	}

	friend FInputStream& operator >> (FInputStream& s, DStr8& o)
	{
		s.Read(o.m_Data, 8);
		return s;
	}
};

class DBoundRect
{
	int16 m_Top;
	int16 m_Bottom;
	int16 m_Left;
	int16 m_Right;

	friend FInputStream& operator >> (FInputStream& s, DBoundRect& o)
	{
		return s >> o.m_Top >> o.m_Bottom >> o.m_Left >> o.m_Right;
	}
};

struct DWad_Vertex
{
	int16 m_X;
	int16 m_Y;

	friend FInputStream& operator >> (FInputStream& s, DWad_Vertex& o)
	{
		return s >> o.m_X >> o.m_Y;
	}
};

struct DWad_LineDef
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
	uint16 m_Flags;
	uint16 m_Function;
	uint16 m_Tag;
	int16 m_iSideRight;
	int16 m_iSideLeft;

	friend FInputStream& operator >> (FInputStream& s, DWad_LineDef& o)
	{
		return s 
			>> o.m_iVertex0 
			>> o.m_iVertex1 >> o.m_Flags
			>> o.m_Function >> o.m_Tag 
			>> o.m_iSideRight >> o.m_iSideLeft;
	}
};

struct DWad_LineDef_Hexen
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
	uint16 m_Flags;
	int16 m_iSideRight;
	int16 m_iSideLeft;
	uint8 m_Function;
	uint8 m_Args[5];

	friend FInputStream& operator >> (FInputStream& s, DWad_LineDef_Hexen& o)
	{
		return s 
			>> o.m_iVertex0 >> o.m_iVertex1
			>> o.m_Flags >> o.m_Function
			>> o.m_Args[0] >> o.m_Args[1]
			>> o.m_Args[2] >> o.m_Args[3]
			>> o.m_Args[4] >> o.m_iSideRight 
			>> o.m_iSideLeft;
	}
};

struct DWad_SideDef
{
	DStr8 m_TextureUpper;
	DStr8 m_TextureLower;
	DStr8 m_TextureMiddle;

	uint16 m_iSector;
	int16 m_OffsetX;
	int16 m_OffsetY;

	friend FInputStream& operator >> (FInputStream& s, DWad_SideDef& o)
	{
		return s 
			>> o.m_OffsetX >> o.m_OffsetY
			>> o.m_TextureUpper >> o.m_TextureLower
			>> o.m_TextureMiddle >> o.m_iSector;
	}
};

struct DWad_Sector
{
	DStr8 m_FloorTexture;
	DStr8 m_CeilingTexture;

	int16 m_FloorHeight;
	int16 m_CeilingHeight;
	int16 m_LightLevel;
	int16 m_Type;
	int16 m_Tag;

	friend FInputStream& operator >> (FInputStream& s, DWad_Sector& o)
	{
		return s 
			>> o.m_FloorHeight >> o.m_CeilingHeight
			>> o.m_FloorTexture >> o.m_CeilingTexture
			>> o.m_LightLevel >> o.m_Type >> o.m_Tag;
	}
};

struct DWad_Subsector
{
	uint16 m_nSegs;
	uint16 m_iFirstSeg;

	friend FInputStream& operator >> (FInputStream& s, DWad_Subsector& o)
	{
		return s >> o.m_nSegs >> o.m_iFirstSeg;
	}
};

struct DWad_Segment
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
	uint16 m_iLineDef;
	uint16 m_iSide;
	int16 m_Offset;
	int16 m_Angle;

	friend FInputStream& operator >> (FInputStream& s, DWad_Segment& o)
	{
		return s
			>> o.m_iVertex0 >> o.m_iVertex1
			>> o.m_Angle >> o.m_iLineDef
			>> o.m_iSide >> o.m_Offset;
	}
};

struct DWad_Node
{
	DBoundRect m_RightBoundRect;
	DBoundRect m_LeftBoundRect;
	uint16 m_iRightChild;
	uint16 m_iLeftChild;
	int16 m_LineX;
	int16 m_LineY;
	int16 m_LineDX;
	int16 m_LineDY;

	friend FInputStream& operator >> (FInputStream& s, DWad_Node& o)
	{
		return s
			>> o.m_LineX >> o.m_LineY
			>> o.m_LineDX >> o.m_LineDY
			>> o.m_RightBoundRect >> o.m_LeftBoundRect
			>> o.m_iRightChild >> o.m_iLeftChild;
	}
};

struct DWad_Thing
{
	int16 m_PosX;
	int16 m_PosY;
	int16 m_Angle;
	int16 m_Type;
	int16 m_Flags;

	friend FInputStream& operator >> (FInputStream& s, DWad_Thing& o)
	{
		return s >> o.m_PosX >> o.m_PosY >> o.m_Angle >> o.m_Type >> o.m_Flags;
	}
};

struct DWad_TextureDef
{
	struct DWad_Patch
	{
		int16 m_OffsetX;
		int16 m_OffsetY;
		int16 m_iPatch;
	} m_Patches[DWAD_MAXPATCHES];

	int16 m_Width;
	int16 m_Height;
	int16 m_nPatches;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Open
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool DWad::Open(const FString& Filename)
{
	m_bHexen = false;

	if (!m_File.Open(Filename))
		return false;

	// Check WAD type
	char pType[4];
	m_File.Read(pType, 4);
	if (FCStringCompare(pType, "IWAD", 4))
		return false;

	FTraceMessage("Parsing IWAD: %s\n", Filename.GetUpperCase().GetPtr());

	int32 nLumps = m_File.ReadLE<int32>();
	int32 DirectoryOffset = m_File.ReadLE<int32>();

	FTraceMessage(" * LUMPS    : %i\n", nLumps);

	// Read directory
	m_File.Seek(F_SEEK_SET, DirectoryOffset);
	m_Directory.SetSize(nLumps);

	for (int i = 0; i < nLumps; i++)
	{
		m_Directory[i].m_Offset = m_File.ReadLE<int32>();
		m_Directory[i].m_Size = m_File.ReadLE<int32>();
		m_File.Read(m_Directory[i].m_pName, 8);

		if (!m_bHexen && FCStringCompare(m_Directory[i].m_pName, "BEHAVIOR", 8) == 0)
			m_bHexen = true;
	}

	LoadPlayPal();
	LoadColorMap();
	LoadTextureDef("TEXTURE1");
	LoadTextureDef("TEXTURE2");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Close
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::Close()
{
	m_LoadedTextures.DeleteClear();
	m_TextureDefs.DeleteClear();
	m_File.Close();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadMap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<DWorld> DWad::LoadMap(const FString& Name)
{
	FTraceMessage("Loading Map : %s\n", Name.GetUpperCase().GetPtr());

	int iStartEntry;
	int nEntries = m_Directory.GetSize();

	for (iStartEntry = 0; iStartEntry < nEntries; iStartEntry++)
	{
		if (FCStringCompare(m_Directory[iStartEntry].m_pName, Name.GetPtr(), 8) == 0)
			break;
	}

	if (iStartEntry == nEntries)
		return FSharedPtr<DWorld>();

	FSharedPtr<DWorld> World(FNew DWorld);

	for (int iEntry = iStartEntry; iEntry < iStartEntry + 10; iEntry++)
		LoadLump(World, iEntry);

	// Post-load
	World->OnLoad();

	return World;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump(DWorld* pWorld, int iEntry)
{
	const LDirectoryEntry& Entry = m_Directory[iEntry];

	m_File.Seek(F_SEEK_SET, Entry.m_Offset);

	// VERTEXES
	if (FCStringCompare(Entry.m_pName, "VERTEXES", 8) == 0)
		LoadLump_Vertices(pWorld, Entry.m_Size);
	
	// LINEDEFS
	else if (FCStringCompare(Entry.m_pName, "LINEDEFS", 8) == 0)
	{
		if (m_bHexen)
			LoadLump_LineDefs_Hexen(pWorld, Entry.m_Size);
		else
			LoadLump_LineDefs(pWorld, Entry.m_Size);
	}

	// SIDEDEFS
	else if (FCStringCompare(Entry.m_pName, "SIDEDEFS", 8) == 0)
		LoadLump_SideDefs(pWorld, Entry.m_Size);

	// SECTORS
	else if (FCStringCompare(Entry.m_pName, "SECTORS", 8) == 0)
		LoadLump_Sectors(pWorld, Entry.m_Size);

	// SSECTOR
	else if (FCStringCompare(Entry.m_pName, "SSECTORS", 8) == 0)
		LoadLump_Subsectors(pWorld, Entry.m_Size);

	// SEGS
	else if (FCStringCompare(Entry.m_pName, "SEGS", 8) == 0)
		LoadLump_Segments(pWorld, Entry.m_Size);

	// NODES
	else if (FCStringCompare(Entry.m_pName, "NODES", 8) == 0)
		LoadLump_Nodes(pWorld, Entry.m_Size);

	// THINGS
	else if (FCStringCompare(Entry.m_pName, "THINGS", 8) == 0)
		LoadLump_Things(pWorld, Entry.m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Vertices
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Vertices(DWorld* pWorld, int LumpSize)
{
	DWad_Vertex Vertex;
	int n = LumpSize / sizeof(Vertex);

	pWorld->m_Vertices.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> Vertex;

		pWorld->m_Vertices[i].x = (fp32)Vertex.m_X;
		pWorld->m_Vertices[i].y = (fp32)Vertex.m_Y;
	}
																   
	FTraceMessage(" * VERTEXES : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_LineDefs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_LineDefs(DWorld* pWorld, int LumpSize)
{
	DWad_LineDef LineDef;
	int n = LumpSize / sizeof(LineDef);

	pWorld->m_Lines.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> LineDef;

		pWorld->m_Lines[i].m_iVertex0 = LineDef.m_iVertex0;
		pWorld->m_Lines[i].m_iVertex1 = LineDef.m_iVertex1;
		pWorld->m_Lines[i].m_iSides[0] = LineDef.m_iSideRight;
		pWorld->m_Lines[i].m_iSides[1] = LineDef.m_iSideLeft;
	}

	FTraceMessage(" * LINEDEFS : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_LineDefs_Hexen
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_LineDefs_Hexen(DWorld* pWorld, int LumpSize)
{
	DWad_LineDef_Hexen LineDef;
	int n = LumpSize / sizeof(LineDef);

	pWorld->m_Lines.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> LineDef;

		pWorld->m_Lines[i].m_iVertex0 = LineDef.m_iVertex0;
		pWorld->m_Lines[i].m_iVertex1 = LineDef.m_iVertex1;
		pWorld->m_Lines[i].m_iSides[0] = LineDef.m_iSideRight;
		pWorld->m_Lines[i].m_iSides[1] = LineDef.m_iSideLeft;
	}

	FTraceMessage(" * LINEDEFS : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_SideDefs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_SideDefs(DWorld* pWorld, int LumpSize)
{
	DWad_SideDef SideDef;
	int n = LumpSize / sizeof(SideDef);

	pWorld->m_Sides.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> SideDef;

		pWorld->m_Sides[i].m_iSector = SideDef.m_iSector;
		pWorld->m_Sides[i].m_OffsetX = (fp32)SideDef.m_OffsetX;
		pWorld->m_Sides[i].m_OffsetY = (fp32)SideDef.m_OffsetY;
		pWorld->m_Sides[i].m_pTextureUpper = LoadWall(SideDef.m_TextureUpper);
		pWorld->m_Sides[i].m_pTextureLower = LoadWall(SideDef.m_TextureLower);
		pWorld->m_Sides[i].m_pTextureMiddle = LoadWall(SideDef.m_TextureMiddle);
	}

	FTraceMessage(" * SIDEDEFS : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Sectors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Sectors(DWorld* pWorld, int LumpSize)
{
	DWad_Sector Sector;
	int n = LumpSize / sizeof(Sector);

	pWorld->m_Sectors.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> Sector;

		pWorld->m_Sectors[i].m_LightLevel = 31 - FClamp(Sector.m_LightLevel >> 3, 0, 31); 
		pWorld->m_Sectors[i].m_FloorHeight = Sector.m_FloorHeight; 
		pWorld->m_Sectors[i].m_CeilingHeight = Sector.m_CeilingHeight; 
		pWorld->m_Sectors[i].m_pTextureFloor = LoadFlat(Sector.m_FloorTexture); 
		pWorld->m_Sectors[i].m_pTextureCeiling = LoadFlat(Sector.m_CeilingTexture); 
	}

	FTraceMessage(" * SECTORS  : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Subsectors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Subsectors(DWorld* pWorld, int LumpSize)
{
	DWad_Subsector Subsector;
	int n = LumpSize / sizeof(Subsector);

	pWorld->m_SubSectors.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> Subsector;

		pWorld->m_SubSectors[i].m_nSegs = Subsector.m_nSegs;
		pWorld->m_SubSectors[i].m_iFirstSeg = Subsector.m_iFirstSeg;
	}

	FTraceMessage(" * SSECTORS : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Segments
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Segments(DWorld* pWorld, int LumpSize)
{
	DWad_Segment Segment;
	int n = LumpSize / sizeof(Segment);

	pWorld->m_Segs.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> Segment;

		pWorld->m_Segs[i].m_iVertex0 = Segment.m_iVertex0;
		pWorld->m_Segs[i].m_iVertex1 = Segment.m_iVertex1;
		pWorld->m_Segs[i].m_iLine = Segment.m_iLineDef;
		pWorld->m_Segs[i].m_Side = Segment.m_iSide;
	}

	FTraceMessage(" * SEGS     : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Nodes
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Nodes(DWorld* pWorld, int LumpSize)
{
	DWad_Node Node;
	int n = LumpSize / sizeof(Node);

	pWorld->m_Nodes.SetSize(n);

	for (int i = 0; i < n; i++)
	{
		m_File >> Node;
	
		pWorld->m_Nodes[i].m_LinePos.x = (fp32)Node.m_LineX;
		pWorld->m_Nodes[i].m_LinePos.y = (fp32)Node.m_LineY;
		pWorld->m_Nodes[i].m_LineNormal.x = (fp32)Node.m_LineDY;
		pWorld->m_Nodes[i].m_LineNormal.y = (fp32)-Node.m_LineDX;
		pWorld->m_Nodes[i].m_iLeftChild = Node.m_iLeftChild;
		pWorld->m_Nodes[i].m_iRightChild = Node.m_iRightChild;
	}

	FTraceMessage(" * NODES    : %i\n", n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLump_Things
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadLump_Things(DWorld* pWorld, int LumpSize)
{
	DWad_Thing Thing;
	int n = LumpSize / sizeof(Thing);

	for (int i = 0; i < n; i++)
	{
		m_File >> Thing;

		if (Thing.m_Type == 1)
		{
			break;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindEntry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const DWad::LDirectoryEntry* DWad::FindEntry(const FString& Name)
{
	for (int i = m_Directory.GetSize(); i--;)
	{
		const LDirectoryEntry& Entry = m_Directory[i];
		if (FCStringCompare(Entry.m_pName, Name.GetPtr(), 8) == 0)
			return &Entry;
	}

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPlayPal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadPlayPal()
{
	const LDirectoryEntry* pEntry = FindEntry("PLAYPAL");

	uint8 PlayPal[768];

	m_File.Seek(F_SEEK_SET, pEntry->m_Offset);
	m_File.Read(PlayPal, 768);

	m_PlayPal.Reset(FNew FPalette);

	for (int i = 0; i < 256; i++)
	{
		int j = i*3;
		m_PlayPal->m_Data[i] = FColor32(PlayPal[j], PlayPal[j+1], PlayPal[j+2]);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadColorMap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadColorMap()
{
	const LDirectoryEntry* pEntry = FindEntry("COLORMAP");

	m_File.Seek(F_SEEK_SET, pEntry->m_Offset);
	
	for (int i = 0; i < 32; i++)
		m_File.Read(m_ColorMap.m_Data[i], 256);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadTextureDef
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadTextureDef(const char* pLumpName)
{
	const LDirectoryEntry* pEntry = FindEntry(pLumpName);
	if (!pEntry)
		return;

	// Seek to lump data
	m_File.Seek(F_SEEK_SET, pEntry->m_Offset);

	int32 nTextures = m_File.ReadLE<int32>();

	// Read offsets
	FArray<int32> Offsets;
	Offsets.SetSize(nTextures);

	for (int i = 0; i < nTextures; i++)
		Offsets[i] = pEntry->m_Offset + m_File.ReadLE<int32>();

	// Read texture defs
	m_TextureDefs.Reserve(nTextures);

	for (int i = 0; i < nTextures; i++)
	{
		DWad_TextureDef* pDef = FNew DWad_TextureDef;
		DStr8 Name;

		m_File.Seek(F_SEEK_SET, Offsets[i]);
		m_File >> Name;

		m_File.ReadLE<int32>(); // 0
		m_File.ReadLE(pDef->m_Width);
		m_File.ReadLE(pDef->m_Height);
		m_File.ReadLE<int32>(); // 0
		m_File.ReadLE(pDef->m_nPatches);

		F_ASSERT(pDef->m_nPatches <= DWAD_MAXPATCHES);
	
		for (int j = 0; j < pDef->m_nPatches; j++)
		{
			DWad_TextureDef::DWad_Patch* pPatch = pDef->m_Patches+j;
			m_File.ReadLE(pPatch->m_OffsetX);
			m_File.ReadLE(pPatch->m_OffsetY);
			m_File.ReadLE(pPatch->m_iPatch);
			m_File.ReadLE<int32>();
		}

		uint32 Key = FHash32(Name);
		m_TextureDefs[Key] = pDef;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadFlat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
DTexture* DWad::LoadFlat(const FString& Name)
{
	if (Name == "F_SKY1")
		return LoadWall("SKY1");

	uint32 Key = FHash32(Name.GetUpperCase());
	FMap<uint32, DTexture*>::LIterator It = m_LoadedTextures.Find(Key);

	if (It)
		return *It;

	// Save file pointer
	fint SavedPos = m_File.GetPosition();

	// Search for texture in dictonary
	const LDirectoryEntry* pEntry = FindEntry(Name);
	if (!pEntry)
		return 0x0;

	m_File.Seek(F_SEEK_SET, pEntry->m_Offset);

	// Flats are always 64x64
	FImage Image;
	Image.Create(FImage::FMT_PALETTE8, 64, 64);
	Image.SetPalette(m_PlayPal);

	m_File.Read(Image.GetDataPtr(), 64*64);

	// Restore file pointer
	m_File.Seek(F_SEEK_SET, SavedPos);

	// Create texture
	DTexture* pTexture = FNew DTexture;
	pTexture->Create(Image, false);

	m_LoadedTextures[Key] = pTexture;

	return pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadWall
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
DTexture* DWad::LoadWall(const FString& Name)
{
	if (Name == "-")
		return 0x0;
		
	uint32 Key = FHash32(Name.GetUpperCase());
	FMap<uint32, DTexture*>::LIterator It = m_LoadedTextures.Find(Key);

	if (It)
		return *It;

	// Find texture def
	FMap<uint32, DWad_TextureDef*>::LIterator DefIt = m_TextureDefs.Find(Key);

	if (!DefIt)
		return 0x0;

	DWad_TextureDef* pDef = *DefIt;

	// Save file pointer
	fint SavedPos = m_File.GetPosition();

	FImage Image;
	FImage PatchImage;
	Image.Create(FImage::FMT_PALETTE8, pDef->m_Width, pDef->m_Height);
	Image.SetPalette(m_PlayPal);

	for (int i = 0; i < pDef->m_nPatches; i++)
	{
		DWad_TextureDef::DWad_Patch* pPatch = pDef->m_Patches+i;
		DStr8 PatchName;
	
		const LDirectoryEntry* pPNameEntry = FindEntry("PNAMES");
		
		m_File.Seek(F_SEEK_SET, pPNameEntry->m_Offset + 4 + 8*pPatch->m_iPatch);
		m_File >> PatchName;
									   
		LoadPicture(PatchName, PatchImage);
		PatchImage.Blit(Image, ivec2(0, 0), ivec2(pPatch->m_OffsetX, pPatch->m_OffsetY), PatchImage.GetDimensions());
	}

	//Image.Save(FStringFormat("c:/%s.tga", Name.GetPtr()));

	// Restore file pointer
	m_File.Seek(F_SEEK_SET, SavedPos);

	// Is this a sky?
	bool bSky = Name.Find("SKY") != -1;

	// Flip image x and y axis
	//if (!bSky)
	//{
	//	int Width = Image.GetWidth();
	//	int Height = Image.GetHeight();

	//	FImage ImageFlip;
	//	ImageFlip.Create(FImage::FMT_PALETTE8, Height, Width);
	//	ImageFlip.SetPalette(m_PlayPal);

	//	for (int y = 0; y < Height; y++)
	//	{
	//		for (int x = 0; x < Width; x++)
	//		{
	//			ImageFlip.SetPixel8(y, x, Image.GetPixel8(x, y));
	//		}
	//	}

	//	Image = ImageFlip;
	//	Image.Save(FStringFormat("c:/%s_flip.tga", Name.GetPtr()));
	//}

	// Create texture
	DTexture* pTexture = FNew DTexture;
	pTexture->Create(Image, bSky);

	m_LoadedTextures[Key] = pTexture;

	return pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPicture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWad::LoadPicture(const FString& Name, FImage& rImage)
{
	const LDirectoryEntry* pEntry = FindEntry(FString(Name).GetUpperCase());
	if (!pEntry)
		return;

	int16 PatchWidth;
	int16 PatchHeight;
	int16 PatchOffsetLeft;
	int16 PatchOffsetTop;

	m_File.Seek(F_SEEK_SET, pEntry->m_Offset);
	m_File >> PatchWidth >> PatchHeight >> PatchOffsetLeft >> PatchOffsetTop;

	// Read column offsets
	FFixedArray<int32> ColumnOffsets(PatchWidth);

	for (int i = 0; i < PatchWidth; i++)
		m_File >> ColumnOffsets[i];

	// Build pixel data
	rImage.Create(FImage::FMT_PALETTE8, PatchWidth, PatchHeight);
	rImage.SetPalette(m_PlayPal);

	for (int i = 0; i < PatchWidth; i++)
	{
		m_File.Seek(F_SEEK_SET, pEntry->m_Offset + ColumnOffsets[i]);

		uint8 RowStart = 0;
		uint8 PixelCount;
		uint8 Dummy;

		while (RowStart != 255)
		{
			m_File >> RowStart;
			
			if (RowStart == 255)
				break;

			m_File >> PixelCount >> Dummy;

			for (int j = 0; j < PixelCount; j++)
			{
				m_File >> Dummy;		
				rImage.SetPixel8(i, RowStart + j, Dummy);
			}

			m_File >> Dummy;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLoadedTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const DTexture* DWad::GetLoadedTexture(const FString& Name) const
{
	uint32 Key = FHash32(Name.GetUpperCase());
	FMap<uint32, DTexture*>::LConstIterator It = m_LoadedTextures.Find(Key);

	if (It)
		return *It;

	return 0x0;
}
