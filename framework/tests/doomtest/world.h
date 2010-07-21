#ifndef ENGINE_MAP_H
#define ENGINE_MAP_H

#include <framework/base/fix.h>
#include <framework/base/array.h>
#include <framework/math/vec2.h>

typedef FVector2<fix32> fvec2;

enum
{
	SECTOR_MAX_EDGES = 16,
};

struct Edge_t
{
	fvec2 m_Vertices[2];
	fix32 m_TexU[2];

	uint16 m_iUpperTexture;
	uint16 m_iLowerTexture;

	void Precalc()
	{
		m_TexU[0] = 0;
		m_TexU[1] = m_Vertices[0].GetDistance(m_Vertices[1]);
	}
};

struct Sector_t
{
	fix32 m_FloorHeight;
	fix32 m_CeilingHeight;

	uint16 m_iFloorTexture;
	uint16 m_iCeilingTexture;

	uint32 m_iEdges[SECTOR_MAX_EDGES];	
};

class World_t
{
	FArray<Edge_t> m_Edges;
	FArray<Sector_t> m_Sectors;
};

//
// BSP definitions
//
struct Edge_BSP_t
{
	uint32 m_iEdge;	
};

struct Sector_BSP_t
{
	uint16 m_iSector;
};

#endif
