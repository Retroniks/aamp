// ----------------------------------------------------------------
// File: compute_indirect_gen.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, Params)
	{
		float Time;
	};
'',

"ComputeProgram": ''
	struct IndirectArgs
	{
		uint nVertices;
		uint nInstances;
		// NOTE: iFirstVertex and iFirstInstance are NOT reliably accessible
		// in shaders via F_VERTEX_ID / F_INSTANCE_ID across all backends.
		// Keep both at 0 and vary nInstances for shader-visible draw indices.
		uint iFirstVertex;
		uint iFirstInstance;
	};

	F_STORAGE_RW(0, IndirectBuffer)
	{
		IndirectArgs Draw[];
	};

	layout(local_size_x = 16) in;

	void main()
	{
		uint i = gl_GlobalInvocationID.x;

		// Animate visibility: oscillate between 0 and 16 active triangles
		float t = sin(Time * 1.5) * 0.5 + 0.5;
		uint nActive = uint(t * 17.0);
		if (nActive > 16u) nActive = 16u;

		// Thread 0 writes the single indirect draw command.
		// nInstances drives how many triangles render; the vertex shader uses
		// F_INSTANCE_ID (gl_InstanceID/SV_InstanceID, always 0-based) as triIdx.
		if (i == 0u)
		{
			Draw[0].nVertices    = 3u;
			Draw[0].nInstances   = nActive;
			Draw[0].iFirstVertex = 0u;
			Draw[0].iFirstInstance = 0u;
		}
	}
''
