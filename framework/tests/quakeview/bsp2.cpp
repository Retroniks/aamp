#include "bsp2.h"
#include "rasterizer.h"

// ----------------------------------------------------------------
// Function:	Render
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::Render(QRasterizer& Raster, const vec3& ViewPos)
{
	Raster.RasterBegin();

	const BSP2Leaf* pLeaf = FindLeaf(ViewPos);
	
	if (pLeaf->m_iCluster != -1)
	{
		const BSP2Cluster& Cluster = m_Clusters[pLeaf->m_iCluster];

		RenderBackToFront(Raster, Cluster, ViewPos, 0);
		//for (int i = 0; i < m_Leafs.GetSize(); i++)
		//{
		//	if (m_Leafs[i].m_iCluster != -1 && Cluster.InPVS(m_Leafs[i].m_iCluster))
		//		RenderLeaf(Raster, &m_Leafs[i]);
		//}
	}

	Raster.RasterEnd();
}


// ----------------------------------------------------------------
// Function:	RenderBackToFront
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::RenderBackToFront(class QRasterizer& Raster, const BSP2Cluster& Cluster, const vec3& ViewPos, int iNode)
{
	if (iNode < 0)
	{
		const BSP2Leaf* pLeaf = &m_Leafs[-iNode-1];

		if (Cluster.InPVS(pLeaf->m_iCluster))
			RenderLeaf(Raster, pLeaf);
		return;
	}

	int iPlane = m_Nodes[iNode].m_iPlane;
	int iChild = Dot(m_Planes[iPlane].m_Normal, ViewPos) - m_Planes[iPlane].m_Distance < 0;

	RenderBackToFront(Raster, Cluster, ViewPos, m_Nodes[iNode].m_iChilden[iChild^1]);
	RenderBackToFront(Raster, Cluster, ViewPos, m_Nodes[iNode].m_iChilden[iChild]);
}

// ----------------------------------------------------------------
// Function:	RenderLeaf
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::RenderLeaf(QRasterizer& Raster, const BSP2Leaf* pLeaf)
{
	int nLeafFace = pLeaf->m_nLeafFace;
	uint16* piLeafFace = &m_iLeafFaces[pLeaf->m_iLeafFace];

	int nFaceVertices;
	uint16 iFaceVertices[32];

	for (int i = 0; i < nLeafFace; i++, piLeafFace++)
	{
		const BSP2Face& Face = m_Faces[*piLeafFace];
		const BSP2Plane& Plane = m_Planes[Face.m_iPlane];

		int nFaceEdge = Face.m_nFaceEdge;
		int32* piFaceEdge = &m_iFaceEdges[Face.m_iFaceEdge];

		F_ASSERT(nFaceEdge < sizeof(iFaceVertices)/2);

		nFaceVertices = 0;

		for (int j = 0; j < nFaceEdge; j++, piFaceEdge++)
		{
			int iEdge = *piFaceEdge;
			if (iEdge >= 0)
				iFaceVertices[nFaceVertices++] = m_Edges[iEdge].m_iVertex0;
			else
				iFaceVertices[nFaceVertices++] = m_Edges[-iEdge].m_iVertex1;
		}

		RenderFace(Raster, Plane.m_Normal, iFaceVertices, nFaceVertices);
	}
}

// ----------------------------------------------------------------
// Function:	RenderFace
// Description: N/A
// ----------------------------------------------------------------
void BSP2World::RenderFace(QRasterizer& Raster, const vec3& Normal, uint16* piV, int nV)
{
	vec3 v[3];

	uint16 iV0 = piV[0];

	for (int i = 1; i < nV-1; i++)
	{
		v[0] = m_Vertices[iV0];
		v[1] = m_Vertices[piV[i]];
		v[2] = m_Vertices[piV[i+1]];
		
		Raster.RasterTriangle(Normal, v, 0x0);
	}
}

// ----------------------------------------------------------------
// Function:	FindLeaf
// Description: N/A
// ----------------------------------------------------------------
const BSP2Leaf* BSP2World::FindLeaf(const vec3& Position) const
{
	int32 iNode = 0;

	do
	{
		int iPlane = m_Nodes[iNode].m_iPlane;
		int iChild = Dot(m_Planes[iPlane].m_Normal, Position) - m_Planes[iPlane].m_Distance < 0;
		iNode = m_Nodes[iNode].m_iChilden[iChild];
	}
	while (iNode > 0);

	return &m_Leafs[-iNode-1];
}
