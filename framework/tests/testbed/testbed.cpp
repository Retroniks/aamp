#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/delegate.h>
#include <framework/base/conc/atomic.h>
#include <framework/base/conc/threadpool.h>
#include <framework/base/math/math.h>
#include <framework/base/time/timer.h>
#include <memory>

#if 0
#	define FSharedPtr std::shared_ptr
#	define FWeakPtr std::weak_ptr
#	define Reset reset
#	define Lock lock
#	define GetHardReferenceCount use_count
#endif

FSharedPtr<int> A(FNew int);
FSharedPtr<int> B(FNew int);

class XSmartPtrTest : public FThreadPoolJob
{
public:
	void operator() ()
	{
		for (int i = 0; i < 1000000; i++)
		{
			FWeakPtr<int> C = A; 
			FWeakPtr<int> D = B; 
			FSharedPtr<int> E = C.Lock(); 
			FSharedPtr<int> F = D.Lock();

			E = F;
			F.Reset();
			E = C.Lock();
			F = B;
			B = F;

			C = D;
			C = C;
//			A.Reset(FNew int);

			//if ( !(i & 15) )
			//	A.Reset();

			//FSharedPtr<int> E = A;

			//if ( !(i & 31) )
			//	A.Reset(FNew int);
 		}
	}
};

int FMain(int nArgs, const char** ppArgs)
{
	FAtomic32 Atomic32(1);
	FAtomicFlag AtomicFlag;

	FScopeTimer t("Test", 0.0f);
	FThreadPool ThreadPool("Test", 4);

	ThreadPool.ScheduleJob(FNew XSmartPtrTest);
	ThreadPool.ScheduleJob(FNew XSmartPtrTest);
	ThreadPool.ScheduleJob(FNew XSmartPtrTest);
	ThreadPool.ScheduleJob(FNew XSmartPtrTest);
	ThreadPool.WaitAllJobs();

	F_VERIFY(A.GetHardReferenceCount() == 1);
	F_VERIFY(B.GetHardReferenceCount() == 1);
}
