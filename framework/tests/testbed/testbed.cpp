#include <framework/base/base.h>
#include <framework/base/random.h>
#include <framework/base/sys/atomic.h>

int main(int nArgs, char** ppArgs)
{
	uint32 a = FRandom::ms_Global.RandomInt32();
	a = FByteSwap32(a);
	FAtomicIncrement(a);
	FTraceMessage("%i\n", a);

	uint64 b = a + 1ULL;

	return 0;
}
