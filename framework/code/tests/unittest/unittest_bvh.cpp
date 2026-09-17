// ----------------------------------------------------------------
// File: unittest_bvh.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/concurrency/thread.h>
#include <framework/base/math/linesegment.h>
#include <framework/graphics/spatial/bvh.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	MakeBoundBox
// Description:	N/A
// ----------------------------------------------------------------
static FBoundBox MakeBoundBox(float32 MinX, float32 MinY, float32 MinZ, float32 MaxX, float32 MaxY, float32 MaxZ)
{
	return FBoundBox(vec3(MinX, MinY, MinZ), vec3(MaxX, MaxY, MaxZ));
}

// ----------------------------------------------------------------
// Function:	ContainsPayload
// Description:	N/A
// ----------------------------------------------------------------
static bool ContainsPayload(const FArray<uint32>& Payloads, int iStart, uint32 Payload)
{
	for (int i = iStart; i < Payloads.GetNum(); i++)
	{
		if (Payloads[i] == Payload)
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	MatchesBoundBoxQuery
// Description:	N/A
// ----------------------------------------------------------------
static bool MatchesBoundBoxQuery(const FArray<uint32>& Payloads, int iStart, FArrayView<const FBvhElement> Elements, const FBoundBox& QueryBounds)
{
	int nExpected = 0;
	for (const FBvhElement& Element : Elements)
	{
		if (Element.m_Bounds.IsValid() && Element.m_Bounds.OverlapsBoundBox(QueryBounds))
		{
			nExpected++;
			if (!ContainsPayload(Payloads, iStart, Element.m_Payload))
				return false;
		}
	}

	return Payloads.GetNum() - iStart == nExpected;
}

// ----------------------------------------------------------------
// Function:	MatchesFrustumQuery
// Description:	N/A
// ----------------------------------------------------------------
static bool MatchesFrustumQuery(const FArray<uint32>& Payloads, FArrayView<const FBvhElement> Elements, const FViewFrustum& Frustum)
{
	int nExpected = 0;
	for (const FBvhElement& Element : Elements)
	{
		if (Element.m_Bounds.IsValid() && Frustum.OverlapsBoundBox(Element.m_Bounds))
		{
			nExpected++;
			if (!ContainsPayload(Payloads, 0, Element.m_Payload))
				return false;
		}
	}

	return Payloads.GetNum() == nExpected;
}

// ----------------------------------------------------------------
// Function:	MakeTestFrustum
// Description:	N/A
// ----------------------------------------------------------------
static FViewFrustum MakeTestFrustum()
{
	FViewFrustum Frustum;
	Frustum.AddPlane(FPlane<float32>(1.0f, 0.0f, 0.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);
	Frustum.AddPlane(FPlane<float32>(-1.0f, 0.0f, 0.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);
	Frustum.AddPlane(FPlane<float32>(0.0f, 1.0f, 0.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);
	Frustum.AddPlane(FPlane<float32>(0.0f, -1.0f, 0.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);
	Frustum.AddPlane(FPlane<float32>(0.0f, 0.0f, 1.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);
	Frustum.AddPlane(FPlane<float32>(0.0f, 0.0f, -1.0f, 10.0f), FViewFrustum::PLANETAG_SIDE);

	return Frustum;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FBvhBuildAndQuery
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBvhBuildAndQuery()
{
	FArray<FBvhElement> Elements;
	Elements.PushBack(FBvhElement{ MakeBoundBox(-4.0f, -4.0f, -4.0f, -2.0f, -2.0f, -2.0f), 10 });
	Elements.PushBack(FBvhElement{ MakeBoundBox(1.0f, 1.0f, 1.0f, 3.0f, 3.0f, 3.0f), 20 });
	Elements.PushBack(FBvhElement{ MakeBoundBox(20.0f, 20.0f, 20.0f, 22.0f, 22.0f, 22.0f), 30 });
	Elements.PushBack(FBvhElement{ MakeBoundBox(-22.0f, -22.0f, -22.0f, -20.0f, -20.0f, -20.0f), 40 });
	Elements.PushBack(FBvhElement{ FBoundBox(), 50 });

	FBvh Bvh;
	FArray<FBvhLeafHandle> Handles;
	Bvh.Build(FArrayView<const FBvhElement>(Elements), Handles);

	if (Bvh.GetNumLeaves() != 4)
		return __LINE__;
	if (Handles.GetNum() != Elements.GetNum())
		return __LINE__;
	if (!Handles[0].IsValid() || !Handles[3].IsValid() || Handles[4].IsValid())
		return __LINE__;

	const FBoundBox QueryBounds = MakeBoundBox(-5.0f, -5.0f, -5.0f, 5.0f, 5.0f, 5.0f);
	FArray<uint32> Payloads;
	Payloads.PushBack(999);
	Bvh.Query(QueryBounds, Payloads);

	if (Payloads.GetFirst() != 999)
		return __LINE__;
	if (!MatchesBoundBoxQuery(Payloads, 1, FArrayView<const FBvhElement>(Elements), QueryBounds))
		return __LINE__;

	const FViewFrustum Frustum = MakeTestFrustum();
	Payloads.Clear();
	Bvh.Query(Frustum, Payloads);
	if (!MatchesFrustumQuery(Payloads, FArrayView<const FBvhElement>(Elements), Frustum))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FBvh", "BuildAndQuery", FUnitTest_FBvhBuildAndQuery);

// ----------------------------------------------------------------
// Function:	FUnitTest_FBvhLineQuery
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBvhLineQuery()
{
	FArray<FBvhElement> Elements;
	Elements.PushBack(FBvhElement{ MakeBoundBox(1.0f, -1.0f, -1.0f, 2.0f, 1.0f, 1.0f), 10 });
	Elements.PushBack(FBvhElement{ MakeBoundBox(6.0f, -1.0f, -1.0f, 7.0f, 1.0f, 1.0f), 20 });
	Elements.PushBack(FBvhElement{ MakeBoundBox(-2.0f, -1.0f, -1.0f, -1.0f, 1.0f, 1.0f), 30 });

	FBvh Bvh;
	Bvh.Build(Elements);
	if (Bvh.GetNumLeaves() != Elements.GetNum())
		return __LINE__;

	FArray<uint32> Payloads;
	Bvh.Query(FLineSegment(vec3(0.0f), vec3(5.0f, 0.0f, 0.0f)), Payloads);
	if (Payloads.GetNum() != 1 || Payloads[0] != 10)
		return __LINE__;

	Payloads.Clear();
	Bvh.Query(FLineSegment(vec3(0.0f, -1.0f, 0.0f), vec3(5.0f, -1.0f, 0.0f)), Payloads);
	if (Payloads.GetNum() != 1 || Payloads[0] != 10)
		return __LINE__;

	Payloads.Clear();
	Bvh.Query(FLineSegment(vec3(6.5f, 0.0f, 0.0f), vec3(8.0f, 0.0f, 0.0f)), Payloads);
	if (Payloads.GetNum() != 1 || Payloads[0] != 20)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FBvh", "LineQuery", FUnitTest_FBvhLineQuery);

// ----------------------------------------------------------------
// Function:	FUnitTest_FBvhMutation
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBvhMutation()
{
	FBvh Bvh;
	Bvh.Reserve(64);
	const FBvhLeafHandle Handle0 = Bvh.Add(MakeBoundBox(-2.0f, -2.0f, -2.0f, -1.0f, -1.0f, -1.0f), 10);
	const FBvhLeafHandle Handle1 = Bvh.Add(MakeBoundBox(1.0f, 1.0f, 1.0f, 2.0f, 2.0f, 2.0f), 20);
	const FBvhLeafHandle InvalidHandle = Bvh.Add(FBoundBox(), 30);

	if (!Handle0.IsValid() || !Handle1.IsValid() || InvalidHandle.IsValid())
		return __LINE__;
	if (Bvh.GetNumLeaves() != 2)
		return __LINE__;
	if (Bvh.Update(Handle0, FBoundBox()))
		return __LINE__;
	if (!Bvh.Remove(Handle1) || Bvh.Remove(Handle1))
		return __LINE__;
	if (Bvh.Update(Handle1, MakeBoundBox(4.0f, 4.0f, 4.0f, 5.0f, 5.0f, 5.0f)))
		return __LINE__;

	const FBvhLeafHandle Handle2 = Bvh.Add(MakeBoundBox(3.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f), 30);
	if (!Handle2.IsValid() || Bvh.Remove(Handle1))
		return __LINE__;

	for (int i = 0; i < 32; i++)
	{
		const float32 Position = float32(i) * 4.0f;
		const FBoundBox Bounds = MakeBoundBox(Position, 0.0f, 0.0f, Position + 1.0f, 1.0f, 1.0f);
		if (!Bvh.Update(Handle0, Bounds))
			return __LINE__;

		FArray<uint32> Payloads;
		Bvh.Query(MakeBoundBox(Position - 0.5f, -1.0f, -1.0f, Position + 1.5f, 2.0f, 2.0f), Payloads);
		if (Payloads.GetNum() != 1 || Payloads[0] != 10)
			return __LINE__;
	}

	Bvh.Rebuild();
	if (!Bvh.Update(Handle0, MakeBoundBox(200.0f, 0.0f, 0.0f, 201.0f, 1.0f, 1.0f)))
		return __LINE__;
	if (!Bvh.Remove(Handle2))
		return __LINE__;
	Bvh.OptimizeCapacity();

	FArray<uint32> RebuiltPayloads;
	Bvh.Query(MakeBoundBox(199.0f, -1.0f, -1.0f, 202.0f, 2.0f, 2.0f), RebuiltPayloads);
	if (RebuiltPayloads.GetNum() != 1 || RebuiltPayloads[0] != 10)
		return __LINE__;

	if (!Bvh.Remove(Handle0))
		return __LINE__;
	if (Bvh.GetNumLeaves() != 0)
		return __LINE__;

	const FBvhLeafHandle Handle3 = Bvh.Add(MakeBoundBox(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f), 40);
	Bvh.Clear();
	if (Bvh.GetNumLeaves() != 0 || Bvh.Remove(Handle3) || Bvh.Update(Handle3, MakeBoundBox(2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 3.0f)))
		return __LINE__;

	const FBvhLeafHandle Handle4 = Bvh.Add(MakeBoundBox(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f), 50);
	Bvh.ClearAndDeallocate();
	if (Bvh.GetNumLeaves() != 0 || Bvh.Remove(Handle4) || Bvh.Update(Handle4, MakeBoundBox(2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 3.0f)))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FBvh", "Mutation", FUnitTest_FBvhMutation);

// ----------------------------------------------------------------
// Function:	NextRandom
// Description:	N/A
// ----------------------------------------------------------------
static uint32 NextRandom(uint32& rState)
{
	rState = rState * 1664525u + 1013904223u;

	return rState;
}

// ----------------------------------------------------------------
// Function:	MakeRandomBoundBox
// Description:	N/A
// ----------------------------------------------------------------
static FBoundBox MakeRandomBoundBox(uint32& rState)
{
	const float32 X = float32(int(NextRandom(rState) % 2001u) - 1000) * 0.25f;
	const float32 Y = float32(int(NextRandom(rState) % 2001u) - 1000) * 0.25f;
	const float32 Z = float32(int(NextRandom(rState) % 2001u) - 1000) * 0.25f;
	const float32 SizeX = float32(NextRandom(rState) % 20u + 1u) * 0.25f;
	const float32 SizeY = float32(NextRandom(rState) % 20u + 1u) * 0.25f;
	const float32 SizeZ = float32(NextRandom(rState) % 20u + 1u) * 0.25f;

	return MakeBoundBox(X, Y, Z, X + SizeX, Y + SizeY, Z + SizeZ);
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FBvhRandomMutation
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBvhRandomMutation()
{
	constexpr int N_ELEMENTS = 512;
	FArray<FBvhElement> Elements;
	FArray<FBvhLeafHandle> Handles;
	Elements.SetNum(N_ELEMENTS);
	Handles.SetNum(N_ELEMENTS);

	for (int i = 0; i < N_ELEMENTS; i++)
	{
		Elements[i].m_Bounds = FBoundBox();
		Elements[i].m_Payload = uint32(i);
	}

	FBvh Bvh;
	uint32 RandomState = 0x94763218u;
	for (int i = 0; i < 40000; i++)
	{
		const int iElement = int(NextRandom(RandomState) % N_ELEMENTS);
		if (!Handles[iElement].IsValid())
		{
			Elements[iElement].m_Bounds = MakeRandomBoundBox(RandomState);
			Handles[iElement] = Bvh.Add(Elements[iElement].m_Bounds, Elements[iElement].m_Payload);
			if (!Handles[iElement].IsValid())
				return __LINE__;
		}
		else if ((NextRandom(RandomState) & 1u) == 0u)
		{
			const FBvhLeafHandle RemovedHandle = Handles[iElement];
			if (!Bvh.Remove(RemovedHandle))
				return __LINE__;
			Elements[iElement].m_Bounds = FBoundBox();
			Handles[iElement] = FBvhLeafHandle();
			if (Bvh.Update(RemovedHandle, MakeRandomBoundBox(RandomState)))
				return __LINE__;
		}
		else
		{
			Elements[iElement].m_Bounds = MakeRandomBoundBox(RandomState);
			if (!Bvh.Update(Handles[iElement], Elements[iElement].m_Bounds))
				return __LINE__;
		}

		if (i % 47 == 0)
			Bvh.Rebuild();
		if (i % 113 == 0)
			Bvh.OptimizeCapacity();

		const FBoundBox QueryBounds = MakeRandomBoundBox(RandomState);
		FArray<uint32> Payloads;
		Bvh.Query(QueryBounds, Payloads);
		if (!MatchesBoundBoxQuery(Payloads, 0, FArrayView<const FBvhElement>(Elements), QueryBounds))
			return __LINE__;
	}

	FArray<uint32> Payloads;
	const FBoundBox QueryBounds = MakeBoundBox(-300.0f, -300.0f, -300.0f, 300.0f, 300.0f, 300.0f);
	Bvh.Query(QueryBounds, Payloads);
	if (!MatchesBoundBoxQuery(Payloads, 0, FArrayView<const FBvhElement>(Elements), QueryBounds))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FBvh", "RandomMutation", FUnitTest_FBvhRandomMutation);

// ----------------------------------------------------------------
// Struct:		LConcurrentQueryContext
// Description:	Shared immutable query test state
// ----------------------------------------------------------------
struct LConcurrentQueryContext
{
	const FBvh* m_pBvh;
	const FBoundBox* m_pQueryBounds;
	int m_nExpectedPayloads;
	std::atomic<int>* m_pFailures;
};

// ----------------------------------------------------------------
// Function:	RunConcurrentQueries
// Description:	N/A
// ----------------------------------------------------------------
static void RunConcurrentQueries(FThread* pThread, void* pUserData)
{
	(void)pThread;
	LConcurrentQueryContext* const pContext = static_cast<LConcurrentQueryContext*>(pUserData);

	for (int i = 0; i < 256; i++)
	{
		FArray<uint32> Payloads;
		pContext->m_pBvh->Query(*pContext->m_pQueryBounds, Payloads);
		if (Payloads.GetNum() != pContext->m_nExpectedPayloads)
		{
			pContext->m_pFailures->fetch_add(1);
			continue;
		}

		for (uint32 Payload = 0; Payload < uint32(pContext->m_nExpectedPayloads); Payload++)
		{
			if (!ContainsPayload(Payloads, 0, Payload))
			{
				pContext->m_pFailures->fetch_add(1);
				break;
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FBvhConcurrentQueries
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBvhConcurrentQueries()
{
	FBvh Bvh;
	for (uint32 i = 0; i < 64; i++)
	{
		const float32 Position = float32(i) * 3.0f;
		if (!Bvh.Add(MakeBoundBox(Position, 0.0f, 0.0f, Position + 1.0f, 1.0f, 1.0f), i).IsValid())
			return __LINE__;
	}

	const FBoundBox QueryBounds = MakeBoundBox(-1.0f, -1.0f, -1.0f, 200.0f, 2.0f, 2.0f);
	std::atomic<int> Failures(0);
	LConcurrentQueryContext Context = { &Bvh, &QueryBounds, 64, &Failures };
	FThread Threads[4];

	for (int i = 0; i < 4; i++)
		Threads[i].Create("BvhQuery", RunConcurrentQueries, &Context);
	for (int i = 0; i < 4; i++)
		Threads[i].Wait();

	if (Failures.load() != 0)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FBvh", "ConcurrentQueries", FUnitTest_FBvhConcurrentQueries);
