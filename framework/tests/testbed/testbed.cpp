#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/delegate.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/math/math.h>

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

float Gaussian(float x, float y, float q = 3.0f)
{
	return FMath::Exp( -(x*x + y*y) / (2*q*q) ) / (F_FP32_PI2*q*q);
}

int main(int nArgs, char** ppArgs)
{
	FPath a = FPath::ConstructFilename("c:\\foo/\\bar/test.exe");
	FPath b = FPath::ConstructDirectory("c:\\foo/\\//bar/test\\\\\\");

	for (int y = 0; y < 3)

	return 0;
}
