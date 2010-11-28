#include "display.h"
#include "world.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Render
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::Render(DRenderContext* pRC)
{
	int iRootNode = m_Nodes.GetSize()-1;

	RenderNode(pRC, iRootNode);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RenderNode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::RenderNode(DRenderContext* pRC, uint16 iNode)
{
	if (!pRC->IsColumnsLeft())
		return;

	pRC->m_Stat_NodesTraversed++;

	if (iNode & 0x8000)
	{
		RenderLeaf(pRC, iNode & 0x7fff);
		return;
	}

	const DNode& Node = m_Nodes[iNode];

	vec2 ViewPos = pRC->GetView()->GetPosition2D();

	if (OnRightSide(Node, ViewPos))
	{
		RenderNode(pRC, Node.m_iRightChild);
		RenderNode(pRC, Node.m_iLeftChild);
	}
	else
	{
		RenderNode(pRC, Node.m_iLeftChild);
		RenderNode(pRC, Node.m_iRightChild);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RenderLeaf
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::RenderLeaf(DRenderContext* pRC, uint16 iLeaf)
{
	const DLeaf& Leaf = m_Leafs[iLeaf];

	int nSegs = Leaf.m_nSegs;
	int iFirstSeg = Leaf.m_iFirstSeg;
	
	DSector* pSector = Leaf.m_pSector;
	DLineSeg* pFirstSeg = &m_Segs[iFirstSeg];
	
	while (nSegs--)
	{
		RenderSegment(pRC, pFirstSeg);
		pFirstSeg++;
	}

	pRC->m_Stat_LeafsRendered++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RenderSegment
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::RenderSegment(DRenderContext* pRC, DLineSeg* pSeg)
{
	const DVertex& v0 = m_Vertices[pSeg->m_iVertex0];
	const DVertex& v1 = m_Vertices[pSeg->m_iVertex1];
	const DLine& Line = m_Lines[pSeg->m_iLine];
	
	const DSide& FrontSide = m_Sides[Line.m_iSides[pSeg->m_Side]];
	const DSector& FrontSector = m_Sectors[FrontSide.m_iSector];

	DTexture* pTextureLower = FrontSide.m_pTextureLower;
	DTexture* pTextureUpper = FrontSide.m_pTextureUpper;
	DTexture* pTextureMiddle = FrontSide.m_pTextureMiddle;
	DTexture* pTextureFloor = FrontSector.m_pTextureFloor;
	DTexture* pTextureCeiling = FrontSector.m_pTextureCeiling;

	uint8 LightLevel = FrontSector.m_LightLevel;

	bool bOneSided = Line.m_iSides[1] < 0;

	if (bOneSided)
	{
		if (FrontSector.m_CeilingHeight > FrontSector.m_FloorHeight)
			pRC->RenderWall(WALLTYPE_MIDDLE, v0, v1, FrontSector.m_CeilingHeight, FrontSector.m_FloorHeight, 0, 1, pTextureMiddle, pTextureFloor, pTextureCeiling, LightLevel);
	}
	else
	{
		const DSide& BackSide = m_Sides[Line.m_iSides[pSeg->m_Side^1]];
		const DSector& BackSector = m_Sectors[BackSide.m_iSector];

		if (BackSector.m_FloorHeight > FrontSector.m_FloorHeight)
			pRC->RenderWall(WALLTYPE_LOWER, v0, v1, BackSector.m_FloorHeight, FrontSector.m_FloorHeight, 0, 1, pTextureLower, pTextureFloor, pTextureCeiling, LightLevel);
		else
			pRC->RenderWall(WALLTYPE_LOWER, v0, v1, FrontSector.m_FloorHeight+0.01f, FrontSector.m_FloorHeight, 0, 1, pTextureLower, pTextureFloor, pTextureCeiling, LightLevel);

		if (BackSector.m_CeilingHeight < FrontSector.m_CeilingHeight)
			pRC->RenderWall(WALLTYPE_UPPER, v0, v1, FrontSector.m_CeilingHeight, BackSector.m_CeilingHeight, 0, 1, pTextureUpper, pTextureFloor, pTextureCeiling, LightLevel);
		else
			pRC->RenderWall(WALLTYPE_UPPER, v0, v1, FrontSector.m_CeilingHeight, FrontSector.m_CeilingHeight-0.01f, 0, 1, pTextureUpper, pTextureFloor, pTextureCeiling, LightLevel);

		//pRC->DebugVector(
		//	vec3(v0.x, FrontSector.m_FloorHeight, v0.y), 
		//	vec3(v1.x, FrontSector.m_FloorHeight, v1.y),		
		//	0xffffffff);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RenderBlueprint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::RenderBlueprint(DRenderContext* pRC)
{
	DDisplay* pDisplay = pRC->GetDisplay();

	pDisplay->Clear();

	int DisplayWidthHalf = pDisplay->GetWidth() / 2;
	int DisplayHeightHalf = pDisplay->GetHeight() / 2;

	int nE = m_Lines.GetSize();
	int nV = m_Vertices.GetSize();

	fp32 Scale = 0.15f + 0.005f*FSin(F_FP32_PI * FSystem::GetTime32());

	for (int i = 0; i < nE; i++)
	{
		int x0 = DisplayWidthHalf + int(Scale * m_Vertices[m_Lines[i].m_iVertex0].x);
		int x1 = DisplayWidthHalf + int(Scale * m_Vertices[m_Lines[i].m_iVertex1].x);
		int y0 = DisplayHeightHalf - int(Scale * m_Vertices[m_Lines[i].m_iVertex0].y);
		int y1 = DisplayHeightHalf - int(Scale * m_Vertices[m_Lines[i].m_iVertex1].y);

		pDisplay->Line(x0, y0, x1, y1, 0xffffffff);
	}

	for (int i = 0; i < nV; i++)
	{
		int x = DisplayWidthHalf + int(Scale * m_Vertices[i].x);
		int y = DisplayHeightHalf - int(Scale * m_Vertices[i].y);

		pDisplay->SetPixelSafe(x, y, 0xffff0000);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLoad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void DWorld::OnLoad()
{
	// Retrive sector pointer for each leaf/subsector
	for (int i = 0; i < m_Leafs.GetSize(); i++)
	{
		DLeaf* pLeaf = &m_Leafs[i];
		DLineSeg* pSeg = &m_Segs[pLeaf->m_iFirstSeg];
		DLine* pLine = &m_Lines[pSeg->m_iLine];
		DSide* pSide = &m_Sides[pLine->m_iSides[pSeg->m_Side]];

		pLeaf->m_pSector = &m_Sectors[pSide->m_iSector];
		pLeaf++;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnRightSide
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int DWorld::OnRightSide(const DNode& Node, const vec2& Pos)
{
	if (Dot(Node.m_LineNormal, Pos - Node.m_LinePos) > 0)
		return 1;

	return 0;
}
