// ----------------------------------------------------------------
// File: ssbo_instance.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

// Per-instance data buffer: x, y position (NDC), hue, padding
// Requires GLSL 430+ (OpenGL 4.3) or Vulkan; guarded below for GL 3.3 compatibility.

"VertexProgram": ''
#if __VERSION__ >= 430
	F_STORAGE_RO(0, InstanceDataBuf)
	{
		vec4 InstanceData[];
	};
#endif

	F_LOCATION(0) out vec3 VColor;

	void main()
	{
		int iInst = F_INSTANCE_ID;
		int vtxIdx = F_VERTEX_ID % 3;

#if __VERSION__ >= 430
		vec4 Data = InstanceData[iInst];
		float cx  = Data.x;
		float cy  = Data.y;
		float hue = Data.z;
#else
		// Fallback: never drawn on GL 3.3 (draw call is capability-guarded)
		float cx  = 0.0;
		float cy  = 0.0;
		float hue = 0.0;
#endif

		float angle = float(vtxIdx) * 2.09439510 - 1.57079633;
		float r = 0.05;
		gl_Position = vec4(cx + cos(angle) * r, cy + sin(angle) * r, 0.0, 1.0);

		float rr = clamp(abs(hue * 6.0 - 3.0) - 1.0, 0.0, 1.0);
		float g  = clamp(2.0 - abs(hue * 6.0 - 2.0), 0.0, 1.0);
		float b  = clamp(2.0 - abs(hue * 6.0 - 4.0), 0.0, 1.0);
		VColor = vec3(rr, g, b);
	}
'',

"FragmentProgram": ''
	F_LOCATION(0) in vec3 VColor;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		OutColor = vec4(VColor, 1.0);
	}
''
