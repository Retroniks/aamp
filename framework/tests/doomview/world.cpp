#include <framework/base/system/system.h>
#include "world.h"

// ----------------------------------------------------------------
// Function:	Render
// Description: N/A
// ----------------------------------------------------------------
void DWorld::Render(DRenderContext* pRC)
{
	int iRootNode = m_Nodes.GetNum() - 1;

	RenderNode(pRC, iRootNode);
}

// ----------------------------------------------------------------
// Function:	RenderNode
// Description: N/A
// ----------------------------------------------------------------
void DWorld::RenderNode(DRenderContext* pRC, uint16 iNode)
{
	if (!pRC->IsColumnsLeft())
		return;

	pRC->m_Stat_NodesTraversed++;

	if (iNode & 0x8000)
	{
		RenderSubsector(pRC, iNode & 0x7fff);
		return;
	}

	const DNode& Node = m_Nodes[iNode];

	vec2 ViewPos = pRC->GetView()->GetPosition2D();

	if (vec2::Dot(Node.m_LineNormal, ViewPos - Node.m_LinePos) > 0)
	{
		// Right side
		RenderNode(pRC, Node.m_iRightChild);
		RenderNode(pRC, Node.m_iLeftChild);
	}
	else
	{
		// Left side
		RenderNode(pRC, Node.m_iLeftChild);
		RenderNode(pRC, Node.m_iRightChild);
	}
}

// ----------------------------------------------------------------
// Function:	RenderSubsector
// Description: N/A
// ----------------------------------------------------------------
void DWorld::RenderSubsector(DRenderContext* pRC, uint16 iSubsector)
{
	const DSubsector& Subsector = m_Subsectors[iSubsector];

	int nSegs = Subsector.m_nSegs;
	int iFirstSeg = Subsector.m_iFirstSeg;
	
	DSector* pSector = Subsector.m_pSector;
	DLineSeg* pSeg = &m_Segs[iFirstSeg];
	
	while (nSegs--)
	{
		RenderSegment(pRC, pSeg);
		pSeg++;
	}

	pRC->m_Stat_SubsectorsRendered++;
}

// ----------------------------------------------------------------
// Function:	RenderSegment
// Description: N/A
// ----------------------------------------------------------------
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

	fp32 TexU0 = FrontSide.m_OffsetX;
	fp32 TexU1 = FrontSide.m_OffsetX + Line.m_Length;

	if (bOneSided)
	{
		if (FrontSector.m_CeilingHeight > FrontSector.m_FloorHeight)
			pRC->RenderWall(WALLTYPE_MIDDLE, v0, v1, FrontSector.m_CeilingHeight, FrontSector.m_FloorHeight, TexU0, TexU1, pTextureMiddle, pTextureFloor, pTextureCeiling, LightLevel);
	}
	else
	{
		const DSide& BackSide = m_Sides[Line.m_iSides[pSeg->m_Side^1]];
		const DSector& BackSector = m_Sectors[BackSide.m_iSector];

		if (BackSector.m_FloorHeight > FrontSector.m_FloorHeight)
			pRC->RenderWall(WALLTYPE_LOWER, v0, v1, BackSector.m_FloorHeight, FrontSector.m_FloorHeight, TexU0, TexU1, pTextureLower, pTextureFloor, pTextureCeiling, LightLevel);
		else
			pRC->RenderWall(WALLTYPE_LOWER, v0, v1, FrontSector.m_FloorHeight+0.01f, FrontSector.m_FloorHeight, TexU0, TexU1, pTextureLower, pTextureFloor, pTextureCeiling, LightLevel);

		if (BackSector.m_CeilingHeight < FrontSector.m_CeilingHeight)
			pRC->RenderWall(WALLTYPE_UPPER, v0, v1, FrontSector.m_CeilingHeight, BackSector.m_CeilingHeight, TexU0, TexU1, pTextureUpper, pTextureFloor, pTextureCeiling, LightLevel);
		else
			pRC->RenderWall(WALLTYPE_UPPER, v0, v1, FrontSector.m_CeilingHeight, FrontSector.m_CeilingHeight-0.01f, TexU0, TexU1, pTextureUpper, pTextureFloor, pTextureCeiling, LightLevel);
	}
}

// ----------------------------------------------------------------
// Function:	RenderBlueprint
// Description: N/A
// ----------------------------------------------------------------
void DWorld::RenderBlueprint(DRenderContext* pRC)
{
	pRC->Clear();

	const int DisplayWidthHalf = pRC->GetFramebuffer().m_Width / 2;
	const int DisplayHeightHalf = pRC->GetFramebuffer().m_Height / 2;

	const int nE = m_Lines.GetNum();
	const int nV = m_Vertices.GetNum();

	const fp32 Scale = 0.15f + 0.005f*(fp32)FMath::Sin(FMath::PI_FP64 * FSystem::GetTime());

	for (int i = 0; i < nE; i++)
	{
		const int x0 = DisplayWidthHalf + int(Scale * m_Vertices[m_Lines[i].m_iVertex0].x);
		const int x1 = DisplayWidthHalf + int(Scale * m_Vertices[m_Lines[i].m_iVertex1].x);
		const int y0 = DisplayHeightHalf - int(Scale * m_Vertices[m_Lines[i].m_iVertex0].y);
		const int y1 = DisplayHeightHalf - int(Scale * m_Vertices[m_Lines[i].m_iVertex1].y);

		pRC->RasterizeLine(x0, y0, x1, y1, 0xffffffff);
	}

	for (int i = 0; i < nV; i++)
	{
		const int x = DisplayWidthHalf + int(Scale * m_Vertices[i].x);
		const int y = DisplayHeightHalf - int(Scale * m_Vertices[i].y);

		pRC->RasterizePixelSafe(x, y, 0xffff0000);
	}
}

// ----------------------------------------------------------------
// Function:	OnLoad
// Description: N/A
// ----------------------------------------------------------------
void DWorld::OnLoad()
{
	// Retrive sector pointer for each Subsector/subsector
	for (int i = 0; i < m_Subsectors.GetNum(); i++)
	{
		DSubsector* pSubsector = &m_Subsectors[i];
		DLineSeg* pSeg = &m_Segs[pSubsector->m_iFirstSeg];
		DLine* pLine = &m_Lines[pSeg->m_iLine];
		DSide* pSide = &m_Sides[pLine->m_iSides[pSeg->m_Side]];

		pSubsector->m_pSector = &m_Sectors[pSide->m_iSector];
		pSubsector++;
	}

	// Compute length for all line segments
	for (int i = 0; i < m_Lines.GetNum(); i++)
	{
		DLine* pLine = &m_Lines[i];
		pLine->m_Length = m_Vertices[pLine->m_iVertex0].GetDistance(m_Vertices[pLine->m_iVertex1]);
	}
}

// ----------------------------------------------------------------
// Function:	GetSector
// Description: N/A
// ----------------------------------------------------------------
const DSector* DWorld::GetSector(const vec2& p)
{
	int iNode = m_Nodes.GetNum()-1;

	while (!(iNode & 0x8000))
	{
		const DNode& Node = m_Nodes[iNode];
		if (vec2::Dot(Node.m_LineNormal, p - Node.m_LinePos) > 0)
			iNode = Node.m_iRightChild;
		else
			iNode = Node.m_iLeftChild;
	}

	return m_Subsectors[iNode & 0x7fff].m_pSector;
}
