// ----------------------------------------------------------------
// File: bvh.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log/log.h>
#include <framework/base/math/linesegment.h>
#include "bvh.h"

#ifdef F_DEBUG
#	define F_ENABLE_BVH_VALIDATION
#endif

// ----------------------------------------------------------------
// Function:	LLineQuery
// Description:	N/A
// ----------------------------------------------------------------
FBvh::LLineQuery::LLineQuery(const FLineSegment& Segment)
{
	const vec3& Direction = Segment.GetDirection();
	m_Start = Segment.GetStart();
	m_Length = Segment.GetLength();
	m_bZeroDirectionX = Direction.x == 0.0f;
	m_bZeroDirectionY = Direction.y == 0.0f;
	m_bZeroDirectionZ = Direction.z == 0.0f;
	m_InverseDirectionX = m_bZeroDirectionX ? 0.0f : 1.0f / Direction.x;
	m_InverseDirectionY = m_bZeroDirectionY ? 0.0f : 1.0f / Direction.y;
	m_InverseDirectionZ = m_bZeroDirectionZ ? 0.0f : 1.0f / Direction.z;
}

// ----------------------------------------------------------------
// Function:	IntersectsLineSegment
// Description:	N/A
// ----------------------------------------------------------------
bool FBvh::LBounds::IntersectsLineSegment(const LLineQuery& Query) const
{
	float32 tMin = 0.0f;
	float32 tMax = Query.m_Length;

	if (Query.m_bZeroDirectionX)
	{
		if (Query.m_Start.x < m_MinX || Query.m_Start.x > m_MaxX)
			return false;
	}
	else
	{
		const float32 t0 = (m_MinX - Query.m_Start.x) * Query.m_InverseDirectionX;
		const float32 t1 = (m_MaxX - Query.m_Start.x) * Query.m_InverseDirectionX;
		tMin = FMax(tMin, FMin(t0, t1));
		tMax = FMin(tMax, FMax(t0, t1));
	}

	if (Query.m_bZeroDirectionY)
	{
		if (Query.m_Start.y < m_MinY || Query.m_Start.y > m_MaxY)
			return false;
	}
	else
	{
		const float32 t0 = (m_MinY - Query.m_Start.y) * Query.m_InverseDirectionY;
		const float32 t1 = (m_MaxY - Query.m_Start.y) * Query.m_InverseDirectionY;
		tMin = FMax(tMin, FMin(t0, t1));
		tMax = FMin(tMax, FMax(t0, t1));
	}

	if (Query.m_bZeroDirectionZ)
	{
		if (Query.m_Start.z < m_MinZ || Query.m_Start.z > m_MaxZ)
			return false;
	}
	else
	{
		const float32 t0 = (m_MinZ - Query.m_Start.z) * Query.m_InverseDirectionZ;
		const float32 t1 = (m_MaxZ - Query.m_Start.z) * Query.m_InverseDirectionZ;
		tMin = FMax(tMin, FMin(t0, t1));
		tMax = FMin(tMax, FMax(t0, t1));
	}

	return tMin <= tMax;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Reserve
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Reserve(int nLeaves)
{
	F_ASSERT(nLeaves >= 0);

	const int nNodes = nLeaves > 0 ? nLeaves * 2 - 1 : 0;
	m_Leaves.Reserve(nLeaves);
	m_Nodes.Reserve(nNodes);
	m_Parents.Reserve(nNodes);
	m_Heights.Reserve(nNodes);
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Clear()
{
	m_Leaves.Clear();
	m_FreeLeafIndices.Clear();
	m_Nodes.Clear();
	m_Parents.Clear();
	m_Heights.Clear();
	m_FreeNodeIndices.Clear();
	m_iRootNode = -1;
	m_nLeaves = 0;

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::ClearAndDeallocate()
{
	m_Leaves.ClearAndDeallocate();
	m_FreeLeafIndices.ClearAndDeallocate();
	m_Nodes.ClearAndDeallocate();
	m_Parents.ClearAndDeallocate();
	m_Heights.ClearAndDeallocate();
	m_FreeNodeIndices.ClearAndDeallocate();
	m_iRootNode = -1;
	m_nLeaves = 0;

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::OptimizeCapacity()
{
	Rebuild();

	int nUsedLeaves = m_Leaves.GetNum();
	while (nUsedLeaves > 0 && m_Leaves[nUsedLeaves - 1].m_iNode < 0)
		nUsedLeaves--;

	if (nUsedLeaves < m_Leaves.GetNum())
		m_Leaves.Shrink(m_Leaves.GetNum() - nUsedLeaves);
	m_FreeLeafIndices.Clear();
	for (int iLeaf = 0; iLeaf < nUsedLeaves; iLeaf++)
	{
		if (m_Leaves[iLeaf].m_iNode < 0)
			m_FreeLeafIndices.PushBack(iLeaf);
	}

	m_Leaves.OptimizeCapacity();
	m_FreeLeafIndices.OptimizeCapacity();
	m_Nodes.OptimizeCapacity();
	m_Parents.OptimizeCapacity();
	m_Heights.OptimizeCapacity();
	m_FreeNodeIndices.OptimizeCapacity();

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif
}

// ----------------------------------------------------------------
// Function:	Build
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Build(FArrayView<const FBvhElement> Elements)
{
	BuildInternal(Elements, nullptr);
}

// ----------------------------------------------------------------
// Function:	Build
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Build(FArrayView<const FBvhElement> Elements, FArray<FBvhLeafHandle>& rHandles)
{
	BuildInternal(Elements, &rHandles);
}

// ----------------------------------------------------------------
// Function:	BuildInternal
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::BuildInternal(FArrayView<const FBvhElement> Elements, FArray<FBvhLeafHandle>* pHandles)
{
	int nValidElements = 0;
	for (const FBvhElement& Element : Elements)
	{
		if (Element.m_Bounds.IsValid())
			nValidElements++;
	}

	Clear();
	Reserve(nValidElements);
	if (pHandles != nullptr)
		pHandles->SetNum(Elements.GetNum());

	FArray<LBuildLeaf> BuildLeaves;
	BuildLeaves.Reserve(nValidElements);

	for (int i = 0; i < Elements.GetNum(); i++)
	{
		const FBvhElement& Element = Elements[i];
		if (!Element.m_Bounds.IsValid())
		{
			if (pHandles != nullptr)
				(*pHandles)[i] = FBvhLeafHandle();
			continue;
		}

		const FBvhLeafHandle Handle = AllocateLeaf();
		if (pHandles != nullptr)
			(*pHandles)[i] = Handle;
		BuildLeaves.PushBack(LBuildLeaf{ GetLeafIndex(Handle), LBounds::Construct(Element.m_Bounds), Element.m_Payload });
	}

	if (BuildLeaves.IsNonEmpty())
		m_iRootNode = BuildNode(BuildLeaves, 0, BuildLeaves.GetNum());

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif
}

// ----------------------------------------------------------------
// Function:	Rebuild
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Rebuild()
{
	FArray<LBuildLeaf> BuildLeaves;
	BuildLeaves.Reserve(m_nLeaves);

	for (int iLeaf = 0; iLeaf < m_Leaves.GetNum(); iLeaf++)
	{
		const LLeaf& Leaf = m_Leaves[iLeaf];
		if (Leaf.m_iNode >= 0)
			BuildLeaves.PushBack(LBuildLeaf{ iLeaf, m_Nodes[Leaf.m_iNode].m_Bounds, m_Nodes[Leaf.m_iNode].GetPayload() });
	}

	m_Nodes.Clear();
	m_Parents.Clear();
	m_Heights.Clear();
	m_FreeNodeIndices.Clear();
	m_iRootNode = -1;

	Reserve(m_nLeaves);
	if (BuildLeaves.IsNonEmpty())
		m_iRootNode = BuildNode(BuildLeaves, 0, BuildLeaves.GetNum());

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif
}

// ----------------------------------------------------------------
// Function:	Add
// Description:	N/A
// ----------------------------------------------------------------
FBvhLeafHandle FBvh::Add(const FBoundBox& Bounds, uint32 Payload)
{
	if (!Bounds.IsValid())
		return FBvhLeafHandle();

	const FBvhLeafHandle Handle = AllocateLeaf();
	InsertLeaf(GetLeafIndex(Handle), LBounds::Construct(Bounds), Payload);

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif

	return Handle;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
bool FBvh::Remove(FBvhLeafHandle Handle)
{
	LLeaf* const pLeaf = GetLeaf(Handle);
	if (pLeaf == nullptr)
		return false;

	const int iLeaf = GetLeafIndex(Handle);
	RemoveLeafNode(pLeaf->m_iNode);
	m_Leaves[iLeaf].m_iNode = -1;
	m_FreeLeafIndices.PushBack(iLeaf);
	m_nLeaves--;

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
bool FBvh::Update(FBvhLeafHandle Handle, const FBoundBox& Bounds)
{
	LLeaf* const pLeaf = GetLeaf(Handle);
	if (pLeaf == nullptr || !Bounds.IsValid())
		return false;

	const int iLeaf = GetLeafIndex(Handle);
	const uint32 Payload = m_Nodes[pLeaf->m_iNode].GetPayload();
	RemoveLeafNode(pLeaf->m_iNode);
	m_Leaves[iLeaf].m_iNode = -1;
	InsertLeaf(iLeaf, LBounds::Construct(Bounds), Payload);

#ifdef F_ENABLE_BVH_VALIDATION
	ValidateTree();
#endif

	return true;
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Query(const FBoundBox& QueryBounds, FArray<uint32>& rPayloads) const
{
	if (!QueryBounds.IsValid() || m_iRootNode < 0)
		return;

	QueryNode(m_iRootNode, LBounds::Construct(QueryBounds), rPayloads);
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Query(const FViewFrustum& Frustum, FArray<uint32>& rPayloads) const
{
	if (m_iRootNode < 0)
		return;

	const uint32 ActivePlaneMask = (F_BIT(Frustum.GetNumPlanes()) - 1u);
	QueryNode(m_iRootNode, Frustum, ActivePlaneMask, rPayloads);
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::Query(const FLineSegment& Segment, FArray<uint32>& rPayloads) const
{
	if (m_iRootNode < 0)
		return;

	QueryNode(m_iRootNode, LLineQuery(Segment), rPayloads);
}

// ----------------------------------------------------------------
// Function:	GetLeaf
// Description:	N/A
// ----------------------------------------------------------------
FBvh::LLeaf* FBvh::GetLeaf(FBvhLeafHandle Handle)
{
	if (!Handle.IsValid() || !m_Leaves.IsValidIndex(GetLeafIndex(Handle)))
		return nullptr;

	LLeaf& Leaf = m_Leaves[GetLeafIndex(Handle)];
	if (Leaf.m_iNode < 0 || Leaf.m_Generation != GetLeafGeneration(Handle))
		return nullptr;

	return &Leaf;
}

// ----------------------------------------------------------------
// Function:	AllocateLeaf
// Description:	N/A
// ----------------------------------------------------------------
FBvhLeafHandle FBvh::AllocateLeaf()
{
	int iLeaf;
	if (m_FreeLeafIndices.IsEmpty())
	{
		iLeaf = m_Leaves.PushBack(LLeaf());
	}
	else
	{
		iLeaf = m_FreeLeafIndices.PopBack();
	}

	LLeaf& Leaf = m_Leaves[iLeaf];
	Leaf.m_Generation = m_NextLeafGeneration++;
	Leaf.m_iNode = -1;

	if (m_NextLeafGeneration == 0)
		m_NextLeafGeneration = 1;

	m_nLeaves++;

	return MakeLeafHandle(iLeaf, Leaf.m_Generation);
}

// ----------------------------------------------------------------
// Function:	AllocateNode
// Description:	N/A
// ----------------------------------------------------------------
int FBvh::AllocateNode()
{
	if (m_FreeNodeIndices.IsEmpty())
	{
		const int iNode = m_Nodes.PushBack(LNode());
		F_UNUSED const int iParent = m_Parents.PushBack(-1);
		F_UNUSED const int iHeight = m_Heights.PushBack(0);
		F_ASSERT(iNode == iParent);
		F_ASSERT(iNode == iHeight);

		return iNode;
	}

	const int iNode = m_FreeNodeIndices.PopBack();
	m_Nodes[iNode] = LNode();
	m_Parents[iNode] = -1;
	m_Heights[iNode] = 0;

	return iNode;
}

// ----------------------------------------------------------------
// Function:	FreeNode
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::FreeNode(int iNode)
{
	F_ASSERT(m_Nodes.IsValidIndex(iNode));
	m_Nodes[iNode] = LNode();
	m_Parents[iNode] = -1;
	m_Heights[iNode] = 0;
	m_FreeNodeIndices.PushBack(iNode);
}

// ----------------------------------------------------------------
// Function:	BuildNode
// Description:	N/A
// ----------------------------------------------------------------
int FBvh::BuildNode(FArray<LBuildLeaf>& rBuildLeaves, int iBegin, int iEnd)
{
	F_ASSERT(iBegin < iEnd);

	const int iNode = AllocateNode();
	if (iEnd - iBegin == 1)
	{
		const LBuildLeaf& BuildLeaf = rBuildLeaves[iBegin];
		m_Nodes[iNode].m_Bounds = BuildLeaf.m_Bounds;
		m_Nodes[iNode].SetLeaf(BuildLeaf.m_Payload);
		m_Leaves[BuildLeaf.m_iLeaf].m_iNode = iNode;

		return iNode;
	}

	float32 MinCenterX = rBuildLeaves[iBegin].m_Bounds.GetCenterAxis(0);
	float32 MinCenterY = rBuildLeaves[iBegin].m_Bounds.GetCenterAxis(1);
	float32 MinCenterZ = rBuildLeaves[iBegin].m_Bounds.GetCenterAxis(2);
	float32 MaxCenterX = MinCenterX;
	float32 MaxCenterY = MinCenterY;
	float32 MaxCenterZ = MinCenterZ;

	for (int i = iBegin + 1; i < iEnd; i++)
	{
		const LBounds& Bounds = rBuildLeaves[i].m_Bounds;
		MinCenterX = FMin(MinCenterX, Bounds.GetCenterAxis(0));
		MinCenterY = FMin(MinCenterY, Bounds.GetCenterAxis(1));
		MinCenterZ = FMin(MinCenterZ, Bounds.GetCenterAxis(2));
		MaxCenterX = FMax(MaxCenterX, Bounds.GetCenterAxis(0));
		MaxCenterY = FMax(MaxCenterY, Bounds.GetCenterAxis(1));
		MaxCenterZ = FMax(MaxCenterZ, Bounds.GetCenterAxis(2));
	}

	int iAxis = 0;
	float32 LargestExtent = MaxCenterX - MinCenterX;
	if (MaxCenterY - MinCenterY > LargestExtent)
	{
		iAxis = 1;
		LargestExtent = MaxCenterY - MinCenterY;
	}
	if (MaxCenterZ - MinCenterZ > LargestExtent)
		iAxis = 2;

	const int iMiddle = iBegin + (iEnd - iBegin) / 2;
	SelectBuildLeaf(rBuildLeaves, iBegin, iEnd, iMiddle, iAxis);
	const int iChild0 = BuildNode(rBuildLeaves, iBegin, iMiddle);
	const int iChild1 = BuildNode(rBuildLeaves, iMiddle, iEnd);
	m_Nodes[iNode].SetInternal(iChild0, iChild1);
	m_Nodes[iNode].m_Bounds = LBounds::GetUnion(m_Nodes[iChild0].m_Bounds, m_Nodes[iChild1].m_Bounds);
	m_Parents[iChild0] = iNode;
	m_Parents[iChild1] = iNode;
	m_Heights[iNode] = uint8(FMax(m_Heights[iChild0], m_Heights[iChild1]) + 1);

	return iNode;
}

// ----------------------------------------------------------------
// Function:	SelectBuildLeaf
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::SelectBuildLeaf(FArray<LBuildLeaf>& rBuildLeaves, int iBegin, int iEnd, int iMiddle, int iAxis)
{
	while (iEnd - iBegin > 1)
	{
		int iLeft = iBegin;
		int iRight = iEnd - 1;
		const float32 Pivot = rBuildLeaves[iBegin + (iEnd - iBegin) / 2].m_Bounds.GetCenterAxis(iAxis);

		while (iLeft <= iRight)
		{
			while (rBuildLeaves[iLeft].m_Bounds.GetCenterAxis(iAxis) < Pivot)
				iLeft++;
			while (rBuildLeaves[iRight].m_Bounds.GetCenterAxis(iAxis) > Pivot)
				iRight--;

			if (iLeft <= iRight)
			{
				rBuildLeaves.Swap(iLeft, iRight);
				iLeft++;
				iRight--;
			}
		}

		if (iMiddle <= iRight)
		{
			iEnd = iRight + 1;
		}
		else if (iMiddle >= iLeft)
		{
			iBegin = iLeft;
		}
		else
		{
			return;
		}
	}
}

// ----------------------------------------------------------------
// Function:	InsertLeaf
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::InsertLeaf(int iLeaf, const LBounds& Bounds, uint32 Payload)
{
	F_ASSERT(m_Leaves.IsValidIndex(iLeaf));

	const int iLeafNode = AllocateNode();
	m_Nodes[iLeafNode].m_Bounds = Bounds;
	m_Nodes[iLeafNode].SetLeaf(Payload);
	m_Leaves[iLeaf].m_iNode = iLeafNode;

	if (m_iRootNode < 0)
	{
		m_iRootNode = iLeafNode;
		return;
	}

	int iSibling = m_iRootNode;
	while (!m_Nodes[iSibling].IsLeaf())
	{
		const int iChild0 = m_Nodes[iSibling].GetChild0();
		const int iChild1 = m_Nodes[iSibling].m_iChild1;
		const float32 SurfaceArea = m_Nodes[iSibling].m_Bounds.GetSurfaceArea();
		const LBounds CombinedBounds = LBounds::GetUnion(m_Nodes[iSibling].m_Bounds, m_Nodes[iLeafNode].m_Bounds);
		const float32 CombinedSurfaceArea = CombinedBounds.GetSurfaceArea();
		const float32 InheritanceCost = 2.0f * (CombinedSurfaceArea - SurfaceArea);
		const float32 Cost = 2.0f * CombinedSurfaceArea;
		const float32 CombinedChild0SurfaceArea = LBounds::GetUnion(m_Nodes[iChild0].m_Bounds, m_Nodes[iLeafNode].m_Bounds).GetSurfaceArea();
		const float32 CombinedChild1SurfaceArea = LBounds::GetUnion(m_Nodes[iChild1].m_Bounds, m_Nodes[iLeafNode].m_Bounds).GetSurfaceArea();
		const float32 Cost0 = (m_Nodes[iChild0].IsLeaf() ? CombinedChild0SurfaceArea : CombinedChild0SurfaceArea - m_Nodes[iChild0].m_Bounds.GetSurfaceArea()) + InheritanceCost;
		const float32 Cost1 = (m_Nodes[iChild1].IsLeaf() ? CombinedChild1SurfaceArea : CombinedChild1SurfaceArea - m_Nodes[iChild1].m_Bounds.GetSurfaceArea()) + InheritanceCost;

		if (Cost < Cost0 && Cost < Cost1)
			break;

		if (Cost0 < Cost1 || (Cost0 == Cost1 && iChild0 < iChild1))
			iSibling = iChild0;
		else
			iSibling = iChild1;
	}

	const int iNewParent = AllocateNode();
	m_Nodes[iNewParent].SetInternal(iSibling, iLeafNode);
	m_Nodes[iNewParent].m_Bounds = LBounds::GetUnion(m_Nodes[iSibling].m_Bounds, m_Nodes[iLeafNode].m_Bounds);
	ReplaceNodeInParent(iSibling, iNewParent);
	m_Parents[iSibling] = iNewParent;
	m_Parents[iLeafNode] = iNewParent;
	m_Heights[iNewParent] = uint8(m_Heights[iSibling] + 1);

	RefitAndBalanceAncestors(iNewParent);
}

// ----------------------------------------------------------------
// Function:	RemoveLeafNode
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::RemoveLeafNode(int iNode)
{
	F_ASSERT(m_Nodes.IsValidIndex(iNode));
	F_ASSERT(m_Nodes[iNode].IsLeaf());

	const int iParent = m_Parents[iNode];
	if (iParent < 0)
	{
		m_iRootNode = -1;
		FreeNode(iNode);
		return;
	}

	const int iGrandParent = m_Parents[iParent];
	const int iSibling = m_Nodes[iParent].GetChild0() == iNode ? m_Nodes[iParent].m_iChild1 : m_Nodes[iParent].GetChild0();

	ReplaceNodeInParent(iParent, iSibling);

	FreeNode(iParent);
	FreeNode(iNode);

	if (iGrandParent >= 0)
		RefitAndBalanceAncestors(iGrandParent);
}

// ----------------------------------------------------------------
// Function:	ReplaceNodeInParent
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::ReplaceNodeInParent(int iOldNode, int iNewNode)
{
	const int iParent = m_Parents[iOldNode];
	m_Parents[iNewNode] = iParent;
	if (iParent < 0)
	{
		m_iRootNode = iNewNode;
	}
	else if (m_Nodes[iParent].GetChild0() == iOldNode)
	{
		m_Nodes[iParent].SetChild0(iNewNode);
	}
	else
	{
		F_ASSERT(m_Nodes[iParent].m_iChild1 == iOldNode);
		m_Nodes[iParent].m_iChild1 = iNewNode;
	}
}

// ----------------------------------------------------------------
// Function:	Balance
// Description:	N/A
// ----------------------------------------------------------------
int FBvh::Balance(int iNode)
{
	F_ASSERT(m_Nodes.IsValidIndex(iNode));
	F_ASSERT(!m_Nodes[iNode].IsFree());

	if (m_Nodes[iNode].IsLeaf() || m_Heights[iNode] < 2)
		return iNode;

	const int iChild0 = m_Nodes[iNode].GetChild0();
	const int iChild1 = m_Nodes[iNode].m_iChild1;
	const int HeightDifference = int(m_Heights[iChild1]) - int(m_Heights[iChild0]);
	if (HeightDifference > 1)
	{
		const int iGrandchild0 = m_Nodes[iChild1].GetChild0();
		const int iGrandchild1 = m_Nodes[iChild1].m_iChild1;
		ReplaceNodeInParent(iNode, iChild1);
		m_Nodes[iChild1].SetChild0(iNode);
		m_Parents[iNode] = iChild1;

		if (m_Heights[iGrandchild0] > m_Heights[iGrandchild1])
		{
			m_Nodes[iChild1].m_iChild1 = iGrandchild0;
			m_Nodes[iNode].m_iChild1 = iGrandchild1;
			m_Parents[iGrandchild0] = iChild1;
			m_Parents[iGrandchild1] = iNode;
		}
		else
		{
			m_Nodes[iChild1].m_iChild1 = iGrandchild1;
			m_Nodes[iNode].m_iChild1 = iGrandchild0;
			m_Parents[iGrandchild0] = iNode;
			m_Parents[iGrandchild1] = iChild1;
		}

		m_Nodes[iNode].m_Bounds = LBounds::GetUnion(m_Nodes[iChild0].m_Bounds, m_Nodes[m_Nodes[iNode].m_iChild1].m_Bounds);
		m_Heights[iNode] = uint8(FMax(m_Heights[iChild0], m_Heights[m_Nodes[iNode].m_iChild1]) + 1);
		m_Nodes[iChild1].m_Bounds = LBounds::GetUnion(m_Nodes[iNode].m_Bounds, m_Nodes[m_Nodes[iChild1].m_iChild1].m_Bounds);
		m_Heights[iChild1] = uint8(FMax(m_Heights[iNode], m_Heights[m_Nodes[iChild1].m_iChild1]) + 1);

		return iChild1;
	}

	if (HeightDifference < -1)
	{
		const int iGrandchild0 = m_Nodes[iChild0].GetChild0();
		const int iGrandchild1 = m_Nodes[iChild0].m_iChild1;
		ReplaceNodeInParent(iNode, iChild0);
		m_Nodes[iChild0].SetChild0(iNode);
		m_Parents[iNode] = iChild0;

		if (m_Heights[iGrandchild0] > m_Heights[iGrandchild1])
		{
			m_Nodes[iChild0].m_iChild1 = iGrandchild0;
			m_Nodes[iNode].SetChild0(iGrandchild1);
			m_Parents[iGrandchild0] = iChild0;
			m_Parents[iGrandchild1] = iNode;
		}
		else
		{
			m_Nodes[iChild0].m_iChild1 = iGrandchild1;
			m_Nodes[iNode].SetChild0(iGrandchild0);
			m_Parents[iGrandchild0] = iNode;
			m_Parents[iGrandchild1] = iChild0;
		}

		m_Nodes[iNode].m_Bounds = LBounds::GetUnion(m_Nodes[m_Nodes[iNode].GetChild0()].m_Bounds, m_Nodes[iChild1].m_Bounds);
		m_Heights[iNode] = uint8(FMax(m_Heights[m_Nodes[iNode].GetChild0()], m_Heights[iChild1]) + 1);
		m_Nodes[iChild0].m_Bounds = LBounds::GetUnion(m_Nodes[iNode].m_Bounds, m_Nodes[m_Nodes[iChild0].m_iChild1].m_Bounds);
		m_Heights[iChild0] = uint8(FMax(m_Heights[iNode], m_Heights[m_Nodes[iChild0].m_iChild1]) + 1);

		return iChild0;
	}

	return iNode;
}

// ----------------------------------------------------------------
// Function:	RefitAndBalanceAncestors
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::RefitAndBalanceAncestors(int iNode)
{
	while (iNode >= 0)
	{
		iNode = Balance(iNode);
		LNode& Node = m_Nodes[iNode];
		if (!Node.IsLeaf())
		{
			const int iChild0 = Node.GetChild0();
			const int iChild1 = Node.m_iChild1;
			Node.m_Bounds = LBounds::GetUnion(m_Nodes[iChild0].m_Bounds, m_Nodes[iChild1].m_Bounds);
			m_Heights[iNode] = uint8(FMax(m_Heights[iChild0], m_Heights[iChild1]) + 1);
		}

		iNode = m_Parents[iNode];
	}
}

// ----------------------------------------------------------------
// Function:	QueryNode
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::QueryNode(int iNode, const LBounds& QueryBounds, FArray<uint32>& rPayloads) const
{
	const LNode& Node = m_Nodes[iNode];
	F_ASSERT(!Node.IsFree());
	if (!Node.m_Bounds.Overlaps(QueryBounds))
		return;

	if (Node.IsLeaf())
	{
		rPayloads.PushBack(Node.GetPayload());
		return;
	}

	QueryNode(Node.GetChild0(), QueryBounds, rPayloads);
	QueryNode(Node.m_iChild1, QueryBounds, rPayloads);
}

// ----------------------------------------------------------------
// Function:	QueryNode
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::QueryNode(int iNode, const FViewFrustum& Frustum, uint32 ActivePlaneMask, FArray<uint32>& rPayloads) const
{
	const LNode& Node = m_Nodes[iNode];
	F_ASSERT(!Node.IsFree());
	uint32 ChildPlaneMask;
	if (!Node.m_Bounds.ClassifyFrustum(Frustum, ActivePlaneMask, ChildPlaneMask))
		return;

	if (Node.IsLeaf())
	{
		rPayloads.PushBack(Node.GetPayload());
		return;
	}

	QueryNode(Node.GetChild0(), Frustum, ChildPlaneMask, rPayloads);
	QueryNode(Node.m_iChild1, Frustum, ChildPlaneMask, rPayloads);
}

// ----------------------------------------------------------------
// Function:	QueryNode
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::QueryNode(int iNode, const LLineQuery& Query, FArray<uint32>& rPayloads) const
{
	const LNode& Node = m_Nodes[iNode];
	F_ASSERT(!Node.IsFree());
	if (!Node.m_Bounds.IntersectsLineSegment(Query))
		return;

	if (Node.IsLeaf())
	{
		rPayloads.PushBack(Node.GetPayload());
		return;
	}

	QueryNode(Node.GetChild0(), Query, rPayloads);
	QueryNode(Node.m_iChild1, Query, rPayloads);
}

#ifdef F_ENABLE_BVH_VALIDATION
// ----------------------------------------------------------------
// Function:	ValidateTree
// Description:	N/A
// ----------------------------------------------------------------
void FBvh::ValidateTree() const
{
	bool bValid = m_Nodes.GetNum() == m_Parents.GetNum() && m_Nodes.GetNum() == m_Heights.GetNum();
	FArray<uint8> VisitedNodes;
	if (bValid)
		VisitedNodes.SetNum(m_Nodes.GetNum(), 0);

	int nNodes = 0;
	int nLeaves = 0;
	if (bValid && m_nLeaves == 0)
		bValid = m_iRootNode == -1;
	else if (bValid && (!m_Nodes.IsValidIndex(m_iRootNode) || m_Parents[m_iRootNode] != -1))
		bValid = false;
	else if (bValid)
	{
		bValid = ValidateNode(m_iRootNode, -1, VisitedNodes, nNodes, nLeaves);
		if (bValid && (nNodes != m_nLeaves * 2 - 1 || nLeaves != m_nLeaves))
			bValid = false;
	}

	for (int iLeaf = 0; bValid && iLeaf < m_Leaves.GetNum(); iLeaf++)
	{
		const int iNode = m_Leaves[iLeaf].m_iNode;
		if (iNode < 0)
			continue;
		if (!m_Nodes.IsValidIndex(iNode) || VisitedNodes[iNode] != 1 || !m_Nodes[iNode].IsLeaf())
		{
			bValid = false;
		}
		else
		{
			VisitedNodes[iNode] = 2;
		}
	}

	for (int iNode = 0; bValid && iNode < m_Nodes.GetNum(); iNode++)
	{
		const LNode& Node = m_Nodes[iNode];
		if (VisitedNodes[iNode] == 0)
		{
			if (!Node.IsFree())
				bValid = false;
		}
		else if (Node.IsFree() || (Node.IsLeaf() ? VisitedNodes[iNode] != 2 : VisitedNodes[iNode] != 1))
		{
			bValid = false;
		}
	}

	if (!F_VERIFY_MSG(bValid, "Tree validation failed"))
		FLog::Error("[FBvh] Tree validation failed");
}

// ----------------------------------------------------------------
// Function:	ValidateNode
// Description:	N/A
// ----------------------------------------------------------------
bool FBvh::ValidateNode(int iNode, int iParent, FArray<uint8>& rVisitedNodes, int& rNumNodes, int& rNumLeaves) const
{
	if (!m_Nodes.IsValidIndex(iNode) || rVisitedNodes[iNode] != 0)
		return false;

	const LNode& Node = m_Nodes[iNode];
	if (Node.IsFree() || m_Parents[iNode] != iParent)
		return false;

	rVisitedNodes[iNode] = 1;
	rNumNodes++;
	if (Node.IsLeaf())
	{
		if (m_Heights[iNode] != 0)
			return false;

		rNumLeaves++;
		return true;
	}

	const int iChild0 = Node.GetChild0();
	const int iChild1 = Node.m_iChild1;
	if (!m_Nodes.IsValidIndex(iChild0) || !m_Nodes.IsValidIndex(iChild1))
		return false;

	const LBounds& Bounds0 = m_Nodes[iChild0].m_Bounds;
	const LBounds& Bounds1 = m_Nodes[iChild1].m_Bounds;
	if (Node.m_Bounds.m_MinX > Bounds0.m_MinX || Node.m_Bounds.m_MaxX < Bounds0.m_MaxX ||
		Node.m_Bounds.m_MinY > Bounds0.m_MinY || Node.m_Bounds.m_MaxY < Bounds0.m_MaxY ||
		Node.m_Bounds.m_MinZ > Bounds0.m_MinZ || Node.m_Bounds.m_MaxZ < Bounds0.m_MaxZ ||
		Node.m_Bounds.m_MinX > Bounds1.m_MinX || Node.m_Bounds.m_MaxX < Bounds1.m_MaxX ||
		Node.m_Bounds.m_MinY > Bounds1.m_MinY || Node.m_Bounds.m_MaxY < Bounds1.m_MaxY ||
		Node.m_Bounds.m_MinZ > Bounds1.m_MinZ || Node.m_Bounds.m_MaxZ < Bounds1.m_MaxZ)
	{
		return false;
	}
	if (m_Heights[iNode] != FMax(m_Heights[iChild0], m_Heights[iChild1]) + 1)
		return false;

	return ValidateNode(iChild0, iNode, rVisitedNodes, rNumNodes, rNumLeaves) &&
		ValidateNode(iChild1, iNode, rVisitedNodes, rNumNodes, rNumLeaves);
}
#endif

// ----------------------------------------------------------------
// Function:	MakeLeafHandle
// Description:	N/A
// ----------------------------------------------------------------
FBvhLeafHandle FBvh::MakeLeafHandle(int iLeaf, uint32 Generation)
{
	F_ASSERT(iLeaf >= 0);
	F_ASSERT(Generation != 0);

	const uint64 Value = uint64(Generation) << 32 | uint64(uint32(iLeaf) + 1);
	return FBvhLeafHandle(Value);
}

// ----------------------------------------------------------------
// Function:	GetLeafIndex
// Description:	N/A
// ----------------------------------------------------------------
int FBvh::GetLeafIndex(FBvhLeafHandle Handle)
{
	F_ASSERT(Handle.IsValid());
	return int(uint32(Handle.GetValue()) - 1);
}

// ----------------------------------------------------------------
// Function:	GetLeafGeneration
// Description:	N/A
// ----------------------------------------------------------------
uint32 FBvh::GetLeafGeneration(FBvhLeafHandle Handle)
{
	F_ASSERT(Handle.IsValid());
	return uint32(Handle.GetValue() >> 32);
}
