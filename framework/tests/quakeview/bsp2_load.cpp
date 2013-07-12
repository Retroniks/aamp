#include "bsp2.h"

FInputStream& operator >> (FInputStream& s, BSP2Header& v)
{
	s.Read(v.m_Magic, 4);
	s >> v.m_Version;

	for (int i = 0; i < 19; i++)
		s >> v.m_LumpInfo[i].m_Offset >> v.m_LumpInfo[i].m_Length;

	return s;
}

void DecompressVis(uint8* in, uint8* out, int nClusters)
{
	int		c;
	uint8	*out_p;
	int		row;

	row = (nClusters+7)>>3;	
	out_p = out;

	do
	{
		if (*in)
		{
			*out_p++ = *in++;
			continue;
		}

		c = in[1];
		in += 2;
		if ((out_p - out) + c > row)
		{
			c = row - (out_p - out);
			F_BREAKPOINT;
		}
		while (c)
		{
			*out_p++ = 0;
			c--;
		}
	} while (out_p - out < row);
}		 

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool BSP2World::Load(FInputStream& rStream)
{
	BSP2Header Header;
	rStream >> Header;

	if (FStrCompare(Header.m_Magic, "IBSP", 4))
		return false;
	if (Header.m_Version != 38)
		return false;

	LoadLump_Nodes(rStream, Header);
	LoadLump_Leafs(rStream, Header);
	LoadLump_Edges(rStream, Header);
	LoadLump_Faces(rStream, Header);
	LoadLump_Planes(rStream, Header);
	LoadLump_Vertices(rStream, Header);
	LoadLump_FaceEdges(rStream, Header);
	LoadLump_LeafFaces(rStream, Header);
	LoadLump_Visibility(rStream, Header);

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadLump_Nodes
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Nodes(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_NODES];
	
	int n = Lump.m_Length / 28;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Nodes.SetLength(n);

	for (int i = 0; i < n; i++)
	{
		rStream >> m_Nodes[i].m_iPlane;
		rStream >> m_Nodes[i].m_iChilden[0];
		rStream >> m_Nodes[i].m_iChilden[1];
		rStream >> m_Nodes[i].m_BoundMin;
		rStream >> m_Nodes[i].m_BoundMax;
		rStream >> m_Nodes[i].m_iFace;
		rStream >> m_Nodes[i].m_nFace;
	}
}

// ----------------------------------------------------------------
// Function:	LoadLump_Leafs
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Leafs(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_LEAFS];

	int n = Lump.m_Length / 28;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Leafs.SetLength(n);

	for (int i = 0; i < n; i++)
	{
		rStream >> m_Leafs[i].m_Brush;
		rStream >> m_Leafs[i].m_iCluster;
		rStream >> m_Leafs[i].m_iArea;
		rStream >> m_Leafs[i].m_BoundMin;
		rStream >> m_Leafs[i].m_BoundMax;
		rStream >> m_Leafs[i].m_iLeafFace;
		rStream >> m_Leafs[i].m_nLeafFace;
		rStream >> m_Leafs[i].m_iBrush;
		rStream >> m_Leafs[i].m_nBrush;
	}
}

// ----------------------------------------------------------------
// Function:	LoadLump_Edges
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Edges(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_EDGES];

	int n = Lump.m_Length / 4;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Edges.SetLength(n);

	for (int i = 0; i < n; i++)
	{
		rStream >> m_Edges[i].m_iVertex0;
		rStream >> m_Edges[i].m_iVertex1;
	}
}

// ----------------------------------------------------------------
// Function:	LoadLump_Faces
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Faces(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_FACES];

	int n = Lump.m_Length / 20;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Faces.SetLength(n);

	for (int i = 0; i < n; i++)
	{
		rStream >> m_Faces[i].m_iPlane;
		rStream >> m_Faces[i].m_PlaneSide;
		rStream >> m_Faces[i].m_iFaceEdge;
		rStream >> m_Faces[i].m_nFaceEdge;
		rStream >> m_Faces[i].m_iTextureInfo;
		rStream >> m_Faces[i].m_LightmapStyles[0];
		rStream >> m_Faces[i].m_LightmapStyles[1];
		rStream >> m_Faces[i].m_LightmapStyles[2];
		rStream >> m_Faces[i].m_LightmapStyles[3];
		rStream >> m_Faces[i].m_LightmapOffset;
	}
}

// ----------------------------------------------------------------
// Function:	LoadLump_Planes
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Planes(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_PLANES];

	int n = Lump.m_Length / 20;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Planes.SetLength(n);

	for (int i = 0; i < n; i++)
	{
		rStream >> m_Planes[i].m_Normal;
		rStream >> m_Planes[i].m_Distance;
		rStream >> m_Planes[i].m_Type;
	}
}

// ----------------------------------------------------------------
// Function:	LoadLump_Vertices
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Vertices(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_VERTICES];

	int n = Lump.m_Length / 12;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_Vertices.SetLength(n);

	for (int i = 0; i < n; i++)
		rStream >> m_Vertices[i];
}

// ----------------------------------------------------------------
// Function:	LoadLump_FaceEdges
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_FaceEdges(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_FACEEDGETABLE];

	int n = Lump.m_Length / 4;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_iFaceEdges.SetLength(n);

	for (int i = 0; i < n; i++)
		rStream >> m_iFaceEdges[i];
}

// ----------------------------------------------------------------
// Function:	LoadLump_LeafFaces
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_LeafFaces(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_LEAFFACETABLE];

	int n = Lump.m_Length / 2;

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);
	m_iLeafFaces.SetLength(n);

	for (int i = 0; i < n; i++)
		rStream >> m_iLeafFaces[i];
}

// ----------------------------------------------------------------
// Function:	LoadLump_Visibility
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::LoadLump_Visibility(FInputStream& rStream, const BSP2Header& Header)
{
	const BSP2LumpInfo& Lump = Header.m_LumpInfo[BSP2LUMP_VISIBILITY];

	rStream.Seek(F_SEEK_BEGIN, Lump.m_Offset);

	uint8* pVis = FNew uint8 [Lump.m_Length];
	rStream.Read(pVis, Lump.m_Length);

	FMemoryReader VisReader(pVis, Lump.m_Length);
	int32 nCluster = VisReader.ReadLE<uint32>();
	
	m_Clusters.SetLength(nCluster);
	
	for (int i = 0; i < nCluster; i++)
	{
		uint32 PVSOffset = VisReader.ReadLE<uint32>(); // PVS
		VisReader.Seek(F_SEEK_CURRENT, 4); // PHS	
	
		DecompressVis(pVis + PVSOffset, m_Clusters[i].m_PVS, nCluster);
	}

	FDelete [] pVis;
}
