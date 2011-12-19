#pragma once

#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>

enum
{
	BSP2LUMP_ENTITIES,
	BSP2LUMP_PLANES,
	BSP2LUMP_VERTICES,
	BSP2LUMP_VISIBILITY,
	BSP2LUMP_NODES,
	BSP2LUMP_TEXTUREINFO,
	BSP2LUMP_FACES,
	BSP2LUMP_LIGHTMAPS,
	BSP2LUMP_LEAFS,
	BSP2LUMP_LEAFFACETABLE,
	BSP2LUMP_LEAFBRUSHTABLE,
	BSP2LUMP_EDGES,
	BSP2LUMP_FACEEDGETABLE,
	BSP2LUMP_MODELS,
	BSP2LUMP_BRUSHES,
	BSP2LUMP_BRUSHSIDES,
	BSP2LUMP_POP,
	BSP2LUMP_AREAS,
	BSP2LUMP_AREAPORTALS,
};

typedef FVector3<int16> vec3i16;

struct BSP2LumpInfo
{
	uint32 m_Offset;
	uint32 m_Length;
};

struct BSP2Header
{
	char m_Magic[4];
	uint32 m_Version;
	BSP2LumpInfo m_LumpInfo[19];
};

struct BSP2Edge
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
};

struct BSP2Face
{
	uint16 m_iPlane;
	uint16 m_PlaneSide;

	uint32 m_iFaceEdge;
	uint16 m_nFaceEdge;

	uint16 m_iTextureInfo;

	uint8 m_LightmapStyles[4];
	uint32 m_LightmapOffset;
};

struct BSP2Plane
{
	vec3 m_Normal;
	fp32 m_Distance;
	uint32 m_Type;
};

struct BSP2Node
{
	uint32 m_iPlane;
	int32 m_iChilden[2];
	vec3i16 m_BoundMin;
	vec3i16 m_BoundMax;
	uint16 m_iFace;
	uint16 m_nFace;
};

struct BSP2Leaf
{
	int32 m_Brush;
	int16 m_iCluster;
	int16 m_iArea;
	vec3i16 m_BoundMin;
	vec3i16 m_BoundMax;
	uint16 m_iLeafFace;
	uint16 m_nLeafFace;
	uint16 m_iBrush;
	uint16 m_nBrush;
};

struct BSP2Cluster
{
	bint InPVS(int iCluster) const { return m_PVS[iCluster>>3] & (1<<(iCluster&7)); }

	uint8 m_PVS[65536/8];
};

struct BSP2TextureInfo
{
	vec3 m_UAxis;
	fp32 m_UOffset;

	vec3 m_VAxis;
	fp32 m_VOffset;

	uint32 m_Flags;
	uint32 m_Value;

	char m_TextureName[32];

	uint32 m_iNext;
};

class BSP2World
{
public:
	bool Load(FInputStream&);
	void Render(class QRasterizer& Raster, const vec3& ViewPos);

	const BSP2Leaf* FindLeaf(const vec3& Position) const;

private:
	void RenderLeaf(class QRasterizer&, const BSP2Leaf*);
	void RenderFace(class QRasterizer&, const vec3& Normal, uint16* piV, int nV);
	void RenderBackToFront(class QRasterizer&, const BSP2Cluster&, const vec3& ViewPos, int iNode);

	void LoadLump_Nodes(FInputStream&, const BSP2Header&);
	void LoadLump_Leafs(FInputStream&, const BSP2Header&);
	void LoadLump_Edges(FInputStream&, const BSP2Header&);
	void LoadLump_Faces(FInputStream&, const BSP2Header&);
	void LoadLump_Planes(FInputStream&, const BSP2Header&);
	void LoadLump_Vertices(FInputStream&, const BSP2Header&);
	void LoadLump_FaceEdges(FInputStream&, const BSP2Header&);
	void LoadLump_LeafFaces(FInputStream&, const BSP2Header&);
	void LoadLump_Visibility(FInputStream&, const BSP2Header&);

	FArray<vec3> m_Vertices;
	FArray<int32> m_iFaceEdges;
	FArray<uint16> m_iLeafFaces;
	FArray<BSP2Edge> m_Edges;
	FArray<BSP2Node> m_Nodes;
	FArray<BSP2Leaf> m_Leafs;
	FArray<BSP2Face> m_Faces;
	FArray<BSP2Plane> m_Planes;
	FArray<BSP2Cluster> m_Clusters;
};
