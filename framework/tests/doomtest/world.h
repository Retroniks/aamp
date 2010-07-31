#ifndef ENGINE_WORLD_H
#define ENGINE_WORLD_H

#include <framework/base/array.h>
#include <framework/math/vec2.h>
#include "render.h"

typedef vec2 DVertex;

struct DLine
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
	int16 m_iSides[2];
};

struct DSide
{
	DTexture* m_pTextureLower;
	DTexture* m_pTextureUpper;
	DTexture* m_pTextureMiddle;

	uint16 m_iSector;
	int16 m_OffsetX;
	int16 m_OffsetY;
};

struct DSector
{
	DTexture* m_pTextureFloor;
	DTexture* m_pTextureCeiling;

	fp32 m_FloorHeight;
	fp32 m_CeilingHeight;

	uint8 m_LightLevel;
};

struct DLineSeg
{
	uint16 m_iVertex0;
	uint16 m_iVertex1;
	uint16 m_iLine;
	uint16 m_Side;
};

struct DNode
{
	vec2 m_LinePos;
	vec2 m_LineNormal;

	uint16 m_iRightChild;
	uint16 m_iLeftChild;
};

struct DLeaf
{
	DSector* m_pSector;
	
	uint16 m_nSegs;
	uint16 m_iFirstSeg;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		DWorld
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class DWorld
{
	friend class DWad;

public:
	void Render(DRenderContext*);
	void RenderBlueprint(DRenderContext*);

	void OnLoad();

private:
	void RenderNode(DRenderContext*, uint16 iNode);
	void RenderLeaf(DRenderContext*, uint16 iLeaf);
	void RenderSegment(DRenderContext*, DLineSeg*);

	int OnRightSide(const DNode& Node, const vec2& Pos);

private:
	FArray<DLine> m_Lines;
	FArray<DSide> m_Sides;
	FArray<DSector> m_Sectors;
	FArray<DVertex> m_Vertices;

	// BSP
	FArray<DNode> m_Nodes;
	FArray<DLeaf> m_Leafs;
	FArray<DLineSeg> m_Segs;
};

#endif
