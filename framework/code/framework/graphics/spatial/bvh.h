// ----------------------------------------------------------------
// File: bvh.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/container/arrayview.h>
#include <framework/base/math/boundbox.h>
#include <framework/base/math/viewfrustum.h>
#include <framework/base/types/handle.h>

class FLineSegment;

using FBvhLeafHandle = FHandle<uint64, 0>;

// ----------------------------------------------------------------
// Struct:		FBvhElement
// Description:	Bounds and caller owned payload for an FBvh leaf
// ----------------------------------------------------------------
struct FBvhElement
{
	FBoundBox m_Bounds;
	uint32 m_Payload;
};

// ----------------------------------------------------------------
// Class:		FBvh
// Description:	Self-balancing axis-aligned bounding box hierarchy with exact leaf bounds
// ----------------------------------------------------------------
class FBvh
{
	F_DELETE_COPY_MOVE_ASSIGN(FBvh);

	// ----------------------------------------------------------------
	// Struct:		LLineQuery
	// Description:	Prepared line segment query state
	// ----------------------------------------------------------------
	struct LLineQuery
	{
		explicit LLineQuery(const FLineSegment& Segment);

		vec3 m_Start;
		float32 m_Length;
		float32 m_InverseDirectionX;
		float32 m_InverseDirectionY;
		float32 m_InverseDirectionZ;
		bool m_bZeroDirectionX;
		bool m_bZeroDirectionY;
		bool m_bZeroDirectionZ;
	};

	// ----------------------------------------------------------------
	// Struct:		LBounds
	// Description:	Compact bounds used by hierarchy nodes
	// ----------------------------------------------------------------
	struct LBounds
	{
		F_INLINE static LBounds Construct(const FBoundBox& Bounds)
		{
			const vec3& Min = Bounds.GetMin();
			const vec3& Max = Bounds.GetMax();
			return LBounds{ Min.x, Min.y, Min.z, Max.x, Max.y, Max.z };
		}

		F_INLINE bool Overlaps(const LBounds& Other) const
		{
			return m_MaxX > Other.m_MinX && m_MinX < Other.m_MaxX &&
				m_MaxY > Other.m_MinY && m_MinY < Other.m_MaxY &&
				m_MaxZ > Other.m_MinZ && m_MinZ < Other.m_MaxZ;
		}

		bool IntersectsLineSegment(const LLineQuery& Query) const;

		F_INLINE static LBounds GetUnion(const LBounds& A, const LBounds& B)
		{
			return LBounds{
				FMin(A.m_MinX, B.m_MinX), FMin(A.m_MinY, B.m_MinY), FMin(A.m_MinZ, B.m_MinZ),
				FMax(A.m_MaxX, B.m_MaxX), FMax(A.m_MaxY, B.m_MaxY), FMax(A.m_MaxZ, B.m_MaxZ)
			};
		}

		F_INLINE float32 GetCenterAxis(int iAxis) const
		{
			if (iAxis == 0)
				return (m_MinX + m_MaxX) * 0.5f;
			if (iAxis == 1)
				return (m_MinY + m_MaxY) * 0.5f;

			return (m_MinZ + m_MaxZ) * 0.5f;
		}

		F_INLINE float32 GetSurfaceArea() const
		{
			const float32 Width = m_MaxX - m_MinX;
			const float32 Height = m_MaxY - m_MinY;
			const float32 Depth = m_MaxZ - m_MinZ;
			return 2.0f * (Width * Height + Width * Depth + Height * Depth);
		}

		F_INLINE bool ClassifyFrustum(const FViewFrustum& Frustum, uint32 ActivePlaneMask, uint32& rChildPlaneMask) const
		{
			rChildPlaneMask = ActivePlaneMask;

			for (int i = 0; i < Frustum.GetNumPlanes(); i++)
			{
				const uint32 PlaneBit = F_BIT(i);
				if ((ActivePlaneMask & PlaneBit) == 0)
					continue;

				const auto& Plane = Frustum.GetPlane(i).GetCoefficients();
				const float32 MaxX = Plane.x >= 0.0f ? m_MaxX : m_MinX;
				const float32 MaxY = Plane.y >= 0.0f ? m_MaxY : m_MinY;
				const float32 MaxZ = Plane.z >= 0.0f ? m_MaxZ : m_MinZ;
				if (Plane.x * MaxX + Plane.y * MaxY + Plane.z * MaxZ + Plane.w < 0.0f)
					return false;

				const float32 MinX = Plane.x >= 0.0f ? m_MinX : m_MaxX;
				const float32 MinY = Plane.y >= 0.0f ? m_MinY : m_MaxY;
				const float32 MinZ = Plane.z >= 0.0f ? m_MinZ : m_MaxZ;
				if (Plane.x * MinX + Plane.y * MinY + Plane.z * MinZ + Plane.w >= 0.0f)
					rChildPlaneMask &= ~PlaneBit;
			}

			return true;
		}

		float32 m_MinX;
		float32 m_MinY;
		float32 m_MinZ;
		float32 m_MaxX;
		float32 m_MaxY;
		float32 m_MaxZ;
	};

	// ----------------------------------------------------------------
	// Struct:		LLeaf
	// Description:	Handle state for a leaf
	// ----------------------------------------------------------------
	struct LLeaf
	{
		uint32 m_Generation = 0;
		int m_iNode = -1;
	};

	// ----------------------------------------------------------------
	// Struct:		LNode
	// Description:	Cache aligned node used during queries
	// ----------------------------------------------------------------
	struct LNode
	{
		F_INLINE bool IsLeaf() const { return m_iChild1 == -1; }
		F_INLINE bool IsFree() const { return m_iChild1 == -2; }
		F_INLINE int GetChild0() const { return int(m_Child0OrPayload); }
		F_INLINE uint32 GetPayload() const { return m_Child0OrPayload; }
		F_INLINE void SetChild0(int iChild0) { m_Child0OrPayload = uint32(iChild0); }
		F_INLINE void SetInternal(int iChild0, int iChild1) { m_Child0OrPayload = uint32(iChild0); m_iChild1 = iChild1; }
		F_INLINE void SetLeaf(uint32 Payload) { m_Child0OrPayload = Payload; m_iChild1 = -1; }

		LBounds m_Bounds;
		uint32 m_Child0OrPayload = 0;
		int m_iChild1 = -2;
	};

	// ----------------------------------------------------------------
	// Struct:		LBuildLeaf
	// Description:	Temporary build input for a live leaf
	// ----------------------------------------------------------------
	struct LBuildLeaf
	{
		int m_iLeaf;
		LBounds m_Bounds;
		uint32 m_Payload;
	};

	F_ASSERT_STATIC(sizeof(LBounds) == 24);
	F_ASSERT_STATIC(sizeof(LLeaf) == 8);
	F_ASSERT_STATIC(sizeof(LNode) == 32);

public:
	FBvh() = default;
	~FBvh() = default;

	// Reserves storage for the specified number of leaves
	void Reserve(int nLeaves);
	// Removes all leaves while retaining allocated storage
	void Clear();
	// Releases all storage and invalidates every handle
	void ClearAndDeallocate();
	// Reduces unused storage without invalidating live handles
	void OptimizeCapacity();

	// Replaces the hierarchy without creating leaf handles
	void Build(FArrayView<const FBvhElement> Elements);
	// Replaces the hierarchy and returns one handle per input element
	void Build(FArrayView<const FBvhElement> Elements, FArray<FBvhLeafHandle>& rHandles);
	// Rebuilds a compact hierarchy while preserving live handles
	void Rebuild();

	// Adds an element and returns an invalid handle when Bounds is invalid
	FBvhLeafHandle Add(const FBoundBox& Bounds, uint32 Payload);
	// Removes the leaf for Handle
	bool Remove(FBvhLeafHandle Handle);
	// Replaces a leaf's bounds while preserving Handle
	bool Update(FBvhLeafHandle Handle, const FBoundBox& Bounds);

	// Appends payloads whose bounds overlap QueryBounds
	void Query(const FBoundBox& QueryBounds, FArray<uint32>& rPayloads) const;
	// Appends payloads whose bounds overlap Frustum
	void Query(const FViewFrustum& Frustum, FArray<uint32>& rPayloads) const;
	// Appends payloads whose bounds intersect Segment
	void Query(const FLineSegment& Segment, FArray<uint32>& rPayloads) const;

	// Returns the number of leaves
	int GetNumLeaves() const { return m_nLeaves; }

private:
	// Returns the leaf for Handle or nullptr when it is stale
	LLeaf* GetLeaf(FBvhLeafHandle Handle);
	// Allocates a leaf slot
	FBvhLeafHandle AllocateLeaf();
	// Allocates a node slot
	int AllocateNode();
	// Releases a node slot
	void FreeNode(int iNode);
	// Replaces the hierarchy and optionally returns leaf handles
	void BuildInternal(FArrayView<const FBvhElement> Elements, FArray<FBvhLeafHandle>* pHandles);
	// Creates a balanced subtree from build leaves
	int BuildNode(FArray<LBuildLeaf>& rBuildLeaves, int iBegin, int iEnd);
	// Selects the specified build leaf position by center axis
	void SelectBuildLeaf(FArray<LBuildLeaf>& rBuildLeaves, int iBegin, int iEnd, int iMiddle, int iAxis);
	// Inserts the specified leaf, bounds, and payload into the hierarchy
	void InsertLeaf(int iLeaf, const LBounds& Bounds, uint32 Payload);
	// Removes a leaf node without releasing the leaf slot
	void RemoveLeafNode(int iNode);
	// Replaces iOldNode with iNewNode in its parent or root
	void ReplaceNodeInParent(int iOldNode, int iNewNode);
	// Rotates an imbalanced subtree and returns its root
	int Balance(int iNode);
	// Updates internal bounds and balances from iNode through the root
	void RefitAndBalanceAncestors(int iNode);
	// Appends overlapping payloads below iNode
	void QueryNode(int iNode, const LBounds& QueryBounds, FArray<uint32>& rPayloads) const;
	// Appends frustum-overlapping payloads below iNode
	void QueryNode(int iNode, const FViewFrustum& Frustum, uint32 ActivePlaneMask, FArray<uint32>& rPayloads) const;
	// Appends segment-intersecting payloads below iNode
	void QueryNode(int iNode, const LLineQuery& Query, FArray<uint32>& rPayloads) const;

	// Logs an error when any tree invariant fails
	void ValidateTree() const;
	// Validates iNode and its descendants
	bool ValidateNode(int iNode, int iParent, FArray<uint8>& rVisitedNodes, int& rNumNodes, int& rNumLeaves) const;

	// Creates a generation checked leaf handle
	static FBvhLeafHandle MakeLeafHandle(int iLeaf, uint32 Generation);
	// Returns the leaf index packed in Handle
	static int GetLeafIndex(FBvhLeafHandle Handle);
	// Returns the leaf generation packed in Handle
	static uint32 GetLeafGeneration(FBvhLeafHandle Handle);

private:
	FArray<LLeaf> m_Leaves;
	FArray<LNode, 64> m_Nodes;
	FArray<int> m_Parents;
	FArray<uint8> m_Heights;
	FArray<int> m_FreeLeafIndices;
	FArray<int> m_FreeNodeIndices;
	uint32 m_NextLeafGeneration = 1;
	int m_iRootNode = -1;
	int m_nLeaves = 0;
};
