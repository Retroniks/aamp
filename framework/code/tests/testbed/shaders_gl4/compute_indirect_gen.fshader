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

"ComputeShader": ''
	F_STORAGE_RO(0, InstanceDataBuffer)
	{
		vec4 InstanceData[];
	};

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
	F_STORAGE_TEXTURE_RW(0, r32f, OutputImage);

	layout(local_size_x = 8, local_size_y = 8) in;

	void main()
	{
		ivec2 Pixel = ivec2(gl_GlobalInvocationID.xy);
		ivec2 Dimensions = imageSize(OutputImage);
		if (all(lessThan(Pixel, Dimensions)))
		{
			float Value = 0.5 + 0.5 * sin(float(Pixel.x + Pixel.y) * 0.35 + Time * 2.0);
			imageStore(OutputImage, Pixel, vec4(Value, 0.0, 0.0, 1.0));
		}

		uint nMaxInstances = uint(InstanceData[0].w);

		// Animate visibility: oscillate between 0 and the input buffer limit
		float t = sin(Time * 1.5) * 0.5 + 0.5;
		uint nActive = uint(t * float(nMaxInstances + 1u));
		if (nActive > nMaxInstances) nActive = nMaxInstances;

		// Thread 0 writes the single indirect draw command.
		// nInstances drives how many triangles render; the vertex shader uses
		// F_INSTANCE_ID (gl_InstanceID/SV_InstanceID, always 0-based) as triIdx.
		if (all(equal(gl_GlobalInvocationID, uvec3(0u))))
		{
			Draw[0].nVertices    = 3u;
			Draw[0].nInstances   = nActive;
			Draw[0].iFirstVertex = 0u;
			Draw[0].iFirstInstance = 0u;
		}
	}
''
