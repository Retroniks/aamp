#include <framework/base/base.h>
#include <framework/base/random.h>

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
*
int main(int nArgs, char** ppArgs)
{
	uint32 a = FRandom::ms_Global.RandomInt32();
	a = FByteSwap32(a);
	FAtomicIncrement(a);
	FTraceMessage("%i\n", a);

	uint64 b = a + 1ULL;

	return 0;
}
