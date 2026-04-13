// ----------------------------------------------------------------
// File: compute_indirect_tri.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
'',

"VertexProgram": ''
	F_LOCATION(0) out vec3 VColor;

	void main()
	{
		int triIdx = F_INSTANCE_ID;
		int vtxIdx = F_VERTEX_ID % 3;

		// Lay out 16 triangles in a 4x4 grid
		int row = triIdx / 4;
		int col = triIdx % 4;

		// Center of each cell in NDC [-1, 1]
		float cx = -1.0 + (float(col) + 0.5) * 0.5;
		float cy = -1.0 + (float(row) + 0.5) * 0.5;

		// Small equilateral triangle — vertices 120 degrees apart, starting at top
		float angle = float(vtxIdx) * 2.09439510 - 1.57079633;
		float r = 0.10;
		gl_Position = vec4(cx + cos(angle) * r, cy + sin(angle) * r, 0.0, 1.0);

		// Hue-based color (golden ratio spacing for variety)
		float h = fract(float(triIdx) * 0.61803399);
		float rr = clamp(abs(h * 6.0 - 3.0) - 1.0, 0.0, 1.0);
		float g  = clamp(2.0 - abs(h * 6.0 - 2.0), 0.0, 1.0);
		float b  = clamp(2.0 - abs(h * 6.0 - 4.0), 0.0, 1.0);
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
