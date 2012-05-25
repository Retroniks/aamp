#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/delegate.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/string.h>

/*
#include "smartptr_mt.h"

FSharedPtr2<int> A(FNew int);
FSharedPtr2<int> B(FNew int);

class XSmartPtrTest : public FThreadPoolJob
{
public:
	void operator() ()
	{
		for (int i = 0; i < 1000000; i++)
		{
			//FWeakPtr2<int> C = A; 
			//FWeakPtr2<int> D = B; 
			//FSharedPtr2<int> E = C.Lock(); 
			//FSharedPtr2<int> F = D.Lock();

			//E = F;
			//F.Reset();
			FSharedPtr2<int> E = A;
		}
	}
};

#include <framework/base/timer.h>
int main(int nArgs, char** ppArgs)
{
	FScopeTimer t("Test", 0.0f);
	FThreadPool ThreadPool(1);

	FReadWriteBarrier();

	ThreadPool.AddJob(FNew XSmartPtrTest);
	ThreadPool.AddJob(FNew XSmartPtrTest);
	ThreadPool.AddJob(FNew XSmartPtrTest);
	ThreadPool.AddJob(FNew XSmartPtrTest);
	ThreadPool.WaitAllJobs();

	F_ASSERT(A.GetUseCount() == 1);
	F_ASSERT(B.GetUseCount() == 1);
}
*/

int main(int nArgs, char** ppArgs)
{
	//int nCollisions0 = 0;
	//int nCollisions1 = 0;

	//FString Str;
	//FRandom Rand;
	//
	//Str.SetLength(8);

	//for (int k = 0; k < 5; k++)
	//{
	//	FMap<uint32, bool> Map0;
	//	FMap<uint32, bool> Map1;

	//	Rand.Seed(Rand.RandomInt32() + (int32)FTimeGetLocalTime());

	//	for (int i = 0; i < 25000; i++)
	//	{
	//		for (int j = Str.GetLength(); j--;)
	//			Str[j] = (char)Rand.RandomInt32(127)+1;

	//		uint32 Hash0 = FHash32(Str);
	//		uint32 Hash1 = FHash32_(Str);

	//		if (Map0.Find(Hash0))
	//			nCollisions0++;
	//		else
	//			Map0[Hash0] = 1;

	//		if (Map1.Find(Hash1))
	//			nCollisions1++;
	//		else
	//			Map1[Hash1] = 1;
	//	}

	//	FTraceMessage("%i iterations..\n", 25000*(k+1));
	//}

	//FTraceMessage("Old collisions: %i\n", nCollisions0);
	//FTraceMessage("New collisions: %i\n", nCollisions1);

	return 0;
}
