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
	uint16 m_iTextureUpper;
	uint16 m_iTextureLower;
	uint16 m_iTextureMiddle;

	uint16 m_iSector;
	int16 m_OffsetX;
	int16 m_OffsetY;
};

struct DSector
{
	fp32 m_FloorHeight;
	fp32 m_CeilingHeight;

	DTexture* m_pFloorTexture;
	DTexture* m_pCeilingTexture;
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
