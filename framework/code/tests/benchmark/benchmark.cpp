#include <framework/base/base.h>
#include <framework/base/math/math.h>
#include <framework/base/math/vectormath.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/quaternion.h>
#include <framework/base/time/timer.h>
#include <framework/base/random/random.h>
#include <framework/base/log/log.h>
#include <framework/consoleapp/consoleapplication.h>

// ----------------------------------------------------------------
// Function:	RunMathBenchmark1
// Description:	N/A
// ----------------------------------------------------------------
static void RunMathBenchmark1()
{
	FLog::Print("Running Benchmark: FMatrix4x4 + FVector3\n");
	FLog::Print("------------------------------------------------------\n");

	// Configuration
	const int nIterations = 15000;

	// Allocate work data for mixed operations
	const int nWorkArraySize = 1000;
	mat4* pMatrices = new mat4[nWorkArraySize];
	mat4* pMatrixResults = new mat4[nWorkArraySize];
	vec3* pVectors = new vec3[nWorkArraySize];
	vec3* pNormals = new vec3[nWorkArraySize];
	vec3* pResults = new vec3[nWorkArraySize];

	FLog::Print("Initializing...\n");

	// Initialize random data
	FRandom Rng(42);

	// Initialize work arrays with random data
	for (int i = 0; i < nWorkArraySize; ++i)
	{
		// Random matrices (rotation + translation + scale)
		const mat4 MatRot = mat4::ConstructRotationXYZ(
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO),
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO),
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO)
		);
		const mat4 MatTrans = mat4::ConstructTranslation(vec3(
			Rng.RandomFloat32(-50.0f, 50.0f),
			Rng.RandomFloat32(-50.0f, 50.0f),
			Rng.RandomFloat32(-50.0f, 50.0f)
		));
		const mat4 MatScale = mat4::ConstructScaling(vec3(
			Rng.RandomFloat32(0.5f, 2.0f),
			Rng.RandomFloat32(0.5f, 2.0f),
			Rng.RandomFloat32(0.5f, 2.0f)
		));
		pMatrices[i] = MatScale * MatRot * MatTrans;

		// Random vectors
		pVectors[i] = vec3(
			Rng.RandomFloat32(-10.0f, 10.0f),
			Rng.RandomFloat32(-10.0f, 10.0f),
			Rng.RandomFloat32(-10.0f, 10.0f)
		);

		// Random normals (normalized vectors)
		vec3 Normal(
			Rng.RandomFloat32(-1.0f, 1.0f),
			Rng.RandomFloat32(-1.0f, 1.0f),
			Rng.RandomFloat32(-1.0f, 1.0f)
		);
		pNormals[i] = vec3::Normalize(Normal);
	}

	// Create view and projection matrices
	const mat4 MatView = FVectorMath::ConstructLookAtMatrix(
		vec3(0.0f, 100.0f, -300.0f),
		vec3(0.0f, 0.0f, 1.0f),
		vec3(0.0f, 1.0f, 0.0f)
	);
	constexpr float32 FovRad = FMath::DegToRad(60.0f);
	const mat4 MatProj = FVectorMath::ConstructPerspectiveProjectionMatrix(FovRad, 16.0f / 9.0f, 0.1f, 1000.0f);
	const mat4 MatViewProj = MatView * MatProj;

	// Start benchmark
	FLog::Print("Running...\n");

	FTimer Timer;
	Timer.Start();

	// Main loop: Matrix and vector operations (vec3)
	for (int Iteration = 0; Iteration < nIterations; ++Iteration)
	{
		const float32 T = float32(Iteration % 100) / 100.0f;

		for (int i = 0; i < nWorkArraySize; ++i)
		{
			const int Idx = i % nWorkArraySize;
			const int Idx2 = (i + 1) % nWorkArraySize;

			// Operation 1: Matrix multiply
			const mat4 Mat1 = pMatrices[Idx] * MatView;

			// Operation 2: Matrix inversion
			const mat4 MatInv = mat4::Inverse(pMatrices[Idx]);

			// Operation 3: Transform vector by matrix (mat4 * vec3)
			const vec3 Vec1 = Mat1 * pVectors[Idx];

			// Operation 4: Transform vector by inverse
			const vec3 Vec2 = MatInv * pVectors[Idx2];

			// Operation 5: Matrix multiply chain
			const mat4 Mat2 = Mat1 * MatProj * pMatrices[Idx2];

			// Operation 6: Vector normalize
			const vec3 Vec3 = vec3::Normalize(Vec1 + Vec2);

			// Operation 7: Vector dot product
			const float32 Dot1 = vec3::Dot(Vec1, Vec3);

			// Operation 8: Matrix transpose
			const mat4 MatTrans = mat4::Transpose3x3(MatInv);

			// Operation 9: Transform normal by transpose
			const vec3 Normal1 = vec3::Normalize(MatTrans * pNormals[Idx]);

			// Operation 10: Vector cross product
			const vec3 Cross1 = vec3::Cross(Vec1, Vec3);

			// Operation 11: Matrix determinant
			const float32 Det1 = mat4::Determinant(Mat2);

			// Operation 12: Transform by projection
			const vec3 Vec4 = MatViewProj * Vec3;

			// Operation 13: Matrix rotation construction
			const mat4 MatRot = mat4::ConstructRotationY(T * FMath::Numbers<float32>::PI);

			// Operation 14: Rotate vector
			const vec3 Rotated = MatRot * Vec1;

			// Operation 15: Vector reflect
			const vec3 Reflected = vec3::Reflect(Vec2, Normal1);

			// Operation 16: Vector project
			const vec3 Projected = vec3::Project(Vec1, Vec3);

			// Operation 17: Matrix multiply
			const mat4 Mat3 = MatTrans * MatRot;

			// Operation 18: Vector addition
			const vec3 Added = Vec1 + Vec2 + Vec3;

			// Operation 19: Matrix scale construction
			const mat4 MatScale = mat4::ConstructScaling(vec3(1.0f + T, 1.0f + T, 1.0f + T));

			// Operation 20: Transform by scale
			const vec3 Scaled = MatScale * Rotated;

			// Operation 21: Vector subtraction
			const vec3 Subtracted = Reflected - Projected;

			// Operation 22: Matrix translation construction
			const mat4 MatTranslate = mat4::ConstructTranslation(vec3(Vec3.x, Vec3.y, Vec3.z));

			// Operation 23: Transform by translation
			const vec3 Translated = MatTranslate * Scaled;

			// Operation 24: Vector lerp
			const vec3 Lerped = Vec1 + (Vec2 - Vec1) * T;

			// Operation 25: Matrix multiply chain
			const mat4 Mat4 = Mat3 * MatScale * MatTranslate;

			// Operation 26: Vector clamp
			const vec3 MinVec = vec3(-10.0f, -10.0f, -10.0f);
			const vec3 MaxVec = vec3(10.0f, 10.0f, 10.0f);
			const vec3 Clamped = vec3::Clamp(Added, MinVec, MaxVec);

			// Operation 27: Cross product chain
			const vec3 Cross2 = vec3::Cross(Cross1, Normal1);

			// Operation 28: Vector negation
			const vec3 Negated = -Subtracted;

			// Operation 29: Vector length
			const float32 Len = vec3::Length(Lerped);

			// Operation 30: Store results to prevent optimization
			pResults[Idx] = Vec4 + Translated + Clamped + Negated + Lerped + Cross2 * (Dot1 + Det1 + Len);
			pMatrixResults[Idx] = Mat4 * Mat2;
		}
	}

	const FDuration Elapsed = Timer.Stop();

	// Hash final results to prevent compiler optimization
	uint64 Hash = FHash64(pResults, sizeof(vec3) * nWorkArraySize);
	Hash ^= FHash64(pMatrixResults, sizeof(mat4) * nWorkArraySize);

	// Print results
	FLog::Print("Completed in %s with hash 0x%llx\n", FStringTools::FormatDurationAutomatic(Elapsed).GetPtr(), Hash);
	FLog::Print("\n");

	// Cleanup
	delete[] pMatrices;
	delete[] pMatrixResults;
	delete[] pVectors;
	delete[] pNormals;
	delete[] pResults;
}

// ----------------------------------------------------------------
// Function:	RunMathBenchmark2
// Description:	N/A
// ----------------------------------------------------------------
static void RunMathBenchmark2()
{
	FLog::Print("Running Benchmark: FMatrix4x4 + FVector4 + FQuaternion\n");
	FLog::Print("------------------------------------------------------\n");

	// Configuration
	const int nIterations = 100000;

	// Allocate work data for mixed operations
	const int nWorkArraySize = 1000;
	mat4* pMatrices = new mat4[nWorkArraySize];
	mat4* pMatrixResults = new mat4[nWorkArraySize];
	quat* pQuaternions = new quat[nWorkArraySize];
	quat* pQuatResults = new quat[nWorkArraySize];
	vec4* pVectors = new vec4[nWorkArraySize];
	vec4* pResults = new vec4[nWorkArraySize];

	FLog::Print("Initializing...\n");

	// Initialize random data
	FRandom Rng(42);

	// Initialize work arrays with random data
	for (int i = 0; i < nWorkArraySize; ++i)
	{
		// Random matrices (rotation + translation + scale)
		const mat4 MatRot = mat4::ConstructRotationXYZ(
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO),
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO),
			Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO)
		);
		const mat4 MatTrans = mat4::ConstructTranslation(vec3(
			Rng.RandomFloat32(-50.0f, 50.0f),
			Rng.RandomFloat32(-50.0f, 50.0f),
			Rng.RandomFloat32(-50.0f, 50.0f)
		));
		const mat4 MatScale = mat4::ConstructScaling(vec3(
			Rng.RandomFloat32(0.5f, 2.0f),
			Rng.RandomFloat32(0.5f, 2.0f),
			Rng.RandomFloat32(0.5f, 2.0f)
		));
		pMatrices[i] = MatScale * MatRot * MatTrans;

		// Random quaternions
		vec4 Axis(Rng.RandomFloat32(-1.0f, 1.0f), Rng.RandomFloat32(-1.0f, 1.0f), Rng.RandomFloat32(-1.0f, 1.0f), 0.0f);
		Axis = vec4::Normalize3(Axis);
		pQuaternions[i] = quat::ConstructAxisAngle(vec3(Axis.x, Axis.y, Axis.z), Rng.RandomFloat32Exc(0.0f, FMath::Numbers<float32>::PI_TWO));

		// Random vectors
		pVectors[i] = vec4(
			Rng.RandomFloat32(-10.0f, 10.0f),
			Rng.RandomFloat32(-10.0f, 10.0f),
			Rng.RandomFloat32(-10.0f, 10.0f),
			1.0f
		);
	}

	// Create view and projection matrices
	const mat4 MatView = FVectorMath::ConstructLookAtMatrix(
		vec3(0.0f, 100.0f, -300.0f),
		vec3(0.0f, 0.0f, 1.0f),
		vec3(0.0f, 1.0f, 0.0f)
	);
	constexpr float32 FovRad = FMath::DegToRad(60.0f);
	const mat4 MatProj = FVectorMath::ConstructPerspectiveProjectionMatrix(FovRad, 16.0f / 9.0f, 0.1f, 1000.0f);

	// Start benchmark
	FLog::Print("Running...\n");

	FTimer Timer;
	Timer.Start();

	// Main loop: Mixed operations per iteration
	for (int Iteration = 0; Iteration < nIterations; ++Iteration)
	{
		const float32 T = float32(Iteration % 100) / 100.0f;

		for (int i = 0; i < nWorkArraySize; ++i)
		{
			const int Idx = i % nWorkArraySize;
			const int Idx2 = (i + 1) % nWorkArraySize;

			// Operation 1: Matrix multiply
			const mat4 Mat1 = pMatrices[Idx] * MatView;

			// Operation 2: Matrix inversion (invert the known-good matrix)
			const mat4 MatInv = mat4::Inverse(pMatrices[Idx]);

			// Operation 3: Transform vector by inverted matrix
			const vec4 Vec1 = MatInv * pVectors[Idx];

			// Operation 4: Quaternion multiply
			const quat Q1 = pQuaternions[Idx] * pQuaternions[Idx2];

			// Operation 5: Quaternion normalize
			const quat QNorm = quat::Normalize(Q1);

			// Operation 6: Rotate vector by quaternion
			const vec4 Vec2 = QNorm * pVectors[Idx2];

			// Operation 7: Quaternion slerp
			const quat QSlerp = quat::Slerp(pQuaternions[Idx], QNorm, T);

			// Operation 8: Vector normalize
			const vec4 Vec3 = vec4::Normalize3(Vec1 + Vec2);

			// Operation 9: Vector dot product
			const float32 Dot = vec4::Dot3(Vec2, Vec3);

			// Operation 10: Matrix transpose
			const mat4 MatTrans = mat4::Transpose3x3(MatInv);

			// Operation 11: Transform by projection
			const vec4 Vec4 = MatProj * Vec3;

			// Operation 12: Quaternion to matrix conversion
			const mat4 MatFromQuat = FVectorMath::ConvertQuaternionToMatrix4x4(QSlerp);

			// Operation 13: Matrix multiply chain
			const mat4 Mat2 = MatFromQuat * MatTrans * pMatrices[Idx2];

			// Operation 14: Vector cross product
			const vec4 Cross = vec4::Cross3(Vec2, Vec3);

			// Operation 15: Vector reflect (manual implementation)
			const float32 DotReflect = vec4::Dot3(Vec1, Vec3);
			const vec4 Reflected = Vec1 - Vec3 * (2.0f * DotReflect);

			// Operation 16: Vector project (manual implementation)
			const float32 DotProj = vec4::Dot3(Vec2, Vec3);
			const float32 LenSqProj = vec4::Dot3(Vec3, Vec3);
			const vec4 Projected = Vec3 * (DotProj / LenSqProj);

			// Operation 17: Perspective divide
			const vec4 NormW = Vec4 / Vec4.w;

			// Operation 18: Quaternion lerp (manual implementation)
			const quat QLerp = quat::Normalize(pQuaternions[Idx] + (QNorm - pQuaternions[Idx]) * (T * 0.5f));

			// Operation 19: Quaternion conjugate
			const quat QInv = quat::Conjugate(QSlerp);

			// Operation 20: Vector length squared
			const float32 LenSq = vec4::Dot3(Cross, Cross);

			// Operation 21: Vector scale
			const vec4 Scaled = Vec2 * Dot;

			// Operation 22: Quaternion multiply with conjugate
			const quat Q2 = QInv * QLerp;

			// Operation 23: Matrix determinant
			const float32 Det = mat4::Determinant(Mat2);

			// Operation 24: Vector lerp
			const vec4 VecLerp = Reflected + (Projected - Reflected) * T;

			// Operation 25: Vector addition
			const vec4 Added = Vec1 + Vec2 + Vec3;

			// Operation 26: Vector clamp
			const vec4 MinVec = vec4(-5.0f, -5.0f, -5.0f, 0.0f);
			const vec4 MaxVec = vec4(5.0f, 5.0f, 5.0f, 1.0f);
			const vec4 Clamped = vec4::Clamp(Scaled, MinVec, MaxVec);

			// Operation 27: Vector subtraction
			const vec4 Subtracted = Vec4 - VecLerp;

			// Operation 28: Quaternion from axis angle
			const vec4 NormAxis = vec4::Normalize3(Vec1);
			const quat QRot = quat::ConstructAxisAngle(vec3(NormAxis.x, NormAxis.y, NormAxis.z), Dot);

			// Operation 29: Vector negation and addition
			const vec4 Negated = -Cross;
			const vec4 Combined = Negated + Added;

			// Operation 30: Store results to prevent optimization
			pResults[Idx] = NormW + Clamped + Subtracted + Combined + vec4(Cross.x, Cross.y, Cross.z, Dot + LenSq + Det);
			pMatrixResults[Idx] = Mat2 * Mat1;
			pQuatResults[Idx] = QRot * Q2;
		}
	}

	const FDuration Elapsed = Timer.Stop();

	// Hash final results to prevent compiler optimization
	uint64 Hash = FHash64(pResults, sizeof(vec4) * nWorkArraySize);
	Hash ^= FHash64(pMatrixResults, sizeof(mat4) * nWorkArraySize);
	Hash ^= FHash64(pQuatResults, sizeof(quat) * nWorkArraySize);

	// Print results
	FLog::Print("Completed in %s with hash 0x%llx\n", FStringTools::FormatDurationAutomatic(Elapsed).GetPtr(), Hash);
	FLog::Print("\n");

	// Cleanup
	delete[] pMatrices;
	delete[] pMatrixResults;
	delete[] pQuaternions;
	delete[] pQuatResults;
	delete[] pVectors;
	delete[] pResults;
}

// ----------------------------------------------------------------
// Class:		FBenchmarkApplication
// Description:	Benchmark application for testing 3D math performance
// ----------------------------------------------------------------
class FBenchmarkApplication : public FConsoleApplication
{
	F_CLASS_DECLARE(FBenchmarkApplication, FConsoleApplication);

public:
	// Main entry
	virtual int Main(int /*nArgs*/, const char** /*ppArgs*/) override final
	{
		RunMathBenchmark1();
		RunMathBenchmark2();
		return 0;
	}
};

// ----------------------------------------------------------------
// Function:	FMain
// Description:	N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	FSharedPtr<FBenchmarkApplication> App = FClassFactory::Create<FBenchmarkApplication>();
	return App->Main(nArgs, ppArgs);
}
