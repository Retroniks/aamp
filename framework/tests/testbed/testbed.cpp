#include <framework/base/base.h>
#include <framework/base/random/random.h>
#include <framework/base/containers/map.h>
#include <framework/base/containers/path.h>
#include <framework/base/containers/string.h>
#include <framework/base/containers/delegate.h>
#include <framework/base/concurrency/atomic.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/math/math.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/interval.h>
#include <framework/base/time/timer.h>

int FMain(int nArgs, const char** ppArgs)
{
	const int n = 2;
	const fp32 r = 0.75f;
	fp32 a = 1.0f;
	fp32 b[n];
	for (int i = 0; i < n; i++)
		b[i] = 1.0f;

	while (a > 0.1f)
	{
		for (int i = 0; i < n; i++)
		{
			b[i] += a * r;
		}
		a = 0.0f;

		for (int i = 0; i < n; i++)
		{
			a += b[i] * r;
			b[i] = 0.0f;
		}

		FLog::Print("%f\n", a);
	}

	/*
	const vec2 basis0 = vec2::Normalize(vec2( 1, 1));
	const vec2 basis1 = vec2::Normalize(vec2(-1, 1));
	const vec2 normal = vec2(0, 1);

	// encode
	const vec2 encodeDir = vec2::Normalize(vec2(0.5123f, 1));
	const fp32 encodeWeight0 = FMath::Square(vec2::Dot(basis0, encodeDir));
	const fp32 encodeWeight1 = FMath::Square(vec2::Dot(basis1, encodeDir));
	const fp32 encodedValue = 666.0f;// vec2::Dot(normal, encodeDir);
	const fp32 encoded0 = 11;// encodedValue * encodeWeight0;
	const fp32 encoded1 = 11;// encodedValue * encodeWeight1;

	// decode
	const vec2 decodeDir = encodeDir;//vec2::Normalize(vec2(1.0f, 1));
	const fp32 decodeWeight0 = FMath::Square(vec2::Dot(basis0, decodeDir));
	const fp32 decodeWeight1 = FMath::Square(vec2::Dot(basis1, decodeDir));
	const fp32 decodedValue = encoded0*decodeWeight0 + encoded1*decodeWeight1;
	*/

	return 0;
}
