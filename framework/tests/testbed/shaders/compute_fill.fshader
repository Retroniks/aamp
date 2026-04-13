// ----------------------------------------------------------------
// File: compute_fill.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, Params)
	{
		float Scalar;
	};
'',

"ComputeProgram": ''
	F_STORAGE_RW(0, OutputBuffer)
	{
		float Data[];
	};

	layout(local_size_x = 64) in;

	void main()
	{
		Data[gl_GlobalInvocationID.x] = float(gl_GlobalInvocationID.x) * Scalar;
	}
''
