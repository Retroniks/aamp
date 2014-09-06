#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/delegate.h>
#include <framework/base/conc/atomic.h>
#include <framework/base/conc/threadpool.h>
#include <framework/base/math/math.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/interval.h>
#include <framework/base/time/timer.h>
#include <memory>

#if 0
#	define FSharedPtr std::shared_ptr
#	define FWeakPtr std::weak_ptr
#	define Reset reset
#	define Lock lock
#	define GetHardReferenceCount use_count
#endif

FSharedPtr<int> A(new int);
FSharedPtr<int> B(new int);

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
//			A.Reset(new int);

			//if ( !(i & 15) )
			//	A.Reset();

			//FSharedPtr<int> E = A;

			//if ( !(i & 31) )
			//	A.Reset(new int);
 		}
	}
};

int FMain(int nArgs, const char** ppArgs)
{
	vec4 a;
	vec4 b;
	vec4::Dot(a, b);

	FInterval<fp32> IntervalA(0, 1);
	FInterval<fp32> IntervalB(1, 3);
	FInterval<fp32> IntervalC(2.5f, 5.0f);
	FInterval<fp32> IntervalD(-2, 2);

	F_VERIFY( !IntervalA.Overlaps(IntervalB) );
	F_VERIFY( !IntervalB.Overlaps(IntervalA) );

	F_VERIFY( IntervalB.Overlaps(IntervalC) );
	F_VERIFY( IntervalC.Overlaps(IntervalB) );

	F_VERIFY( !IntervalC.Overlaps(IntervalD) );
	F_VERIFY( !IntervalD.Overlaps(IntervalC) );

	F_VERIFY( IntervalD.Overlaps(IntervalA) );
	F_VERIFY( IntervalD.Overlaps(IntervalB) );
	F_VERIFY( IntervalA.Overlaps(IntervalD) );
	F_VERIFY( IntervalB.Overlaps(IntervalD) );

	FMatrix4 M;
	M.ConstructTranslation(vec3(10, 20, 30));

	vec4 r0 = M.GetRowV4(0);
	vec4 c0 = M.GetColumnV4(0);
	fp32* k = M.GetPtr();

	FAtomic32 Atomic32(1);
	FAtomicFlag AtomicFlag;

	FScopeLogTimer t("", "Test", 0.0f);
	FThreadPool ThreadPool("Test", 4);

	ThreadPool.ScheduleJob(new XSmartPtrTest);
	ThreadPool.ScheduleJob(new XSmartPtrTest);
	ThreadPool.ScheduleJob(new XSmartPtrTest);
	ThreadPool.ScheduleJob(new XSmartPtrTest);
	ThreadPool.WaitAllJobs();

	F_VERIFY(A.GetHardReferenceCount() == 1);
	F_VERIFY(B.GetHardReferenceCount() == 1);

	return 0;
}
