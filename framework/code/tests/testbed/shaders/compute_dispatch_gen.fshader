// ----------------------------------------------------------------
// File: compute_dispatch_gen.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"ComputeShader": ''
	F_STORAGE_RW(0, DispatchBuffer)
	{
		uint GroupCountX;
		uint GroupCountY;
		uint GroupCountZ;
	};

	layout(local_size_x = 1) in;

	void main()
	{
		GroupCountX = 4u;
		GroupCountY = 4u;
		GroupCountZ = 1u;
	}
''
