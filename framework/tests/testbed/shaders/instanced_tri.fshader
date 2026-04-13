// ----------------------------------------------------------------
// File: instanced_tri.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"VertexProgram": ''
	F_LOCATION(0) out vec3 VColor;

	void main()
	{
		int iInst = F_INSTANCE_ID;
		int vtxIdx = F_VERTEX_ID % 3;

		// 5x5 grid across the top strip
		int row = iInst / 5;
		int col = iInst % 5;
		float cx = -0.80 + float(col) * 0.40;
		float cy = 0.88 - float(row) * 0.12;

		float angle = float(vtxIdx) * 2.09439510 - 1.57079633;
		float r = 0.05;
		gl_Position = vec4(cx + cos(angle) * r, cy + sin(angle) * r, 0.0, 1.0);

		float h = fract(float(iInst) * 0.61803399);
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
