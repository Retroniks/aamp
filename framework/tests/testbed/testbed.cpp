#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/function.h>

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

void Test(int a, int b)
{
	F_BREAKPOINT;
}

class XFoo : public FClass
{
	int x;

public:
	XFoo() : x(54) { }

	void Test(int a, int b)
	{
		FTraceMessage("%i\n", x);
		F_BREAKPOINT;
	}
};

int main(int nArgs, char** ppArgs)
{
	FSharedPtr<XFoo> Foo(FNew XFoo);
	FDelegate2<int, int> DelegateA = FDelegate2<int, int>::StaticConstruct<&Test>();
	FDelegate2<int, int> DelegateB = FDelegate2<int, int>::MemberConstruct<XFoo, &XFoo::Test>(Foo);
	//FDelegate0<> DelegateB = FDelegate0<>::MemberConstruct<XFoo, &XFoo::Test>((XFoo*)Foo);

	DelegateA(0, 5);

	return 0;
}
