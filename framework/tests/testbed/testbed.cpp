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

int FMain(int nArgs, const char** ppArgs)
{
	FScopeLogTimer t("", "Elapsed Time: %s\n", 0.0f);

	vec4 v(1, 2, 3, 4);
	vec4 a(0, 0, 0, 0);

	for (int i = 0; i < 300000000; i++)
	{
		//v.Normalize3();
		//v.NormalizeW();
		//a += v * a;

		//v = v128_Normalize3(v);
		//v = v128_NormalizeW(v);
		//a = v128_Add(a, v128_Mul(v, a));

		a.x += vec4::Dot4(a, v);
		a.y += vec4::Dot4(a, v);
	}

	return a.x > a.y ? 1 : 0;
}
