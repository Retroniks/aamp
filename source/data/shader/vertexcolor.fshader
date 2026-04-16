// ----------------------------------------------------------------
// File: vertexcolor.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjectionMat;
	};
'',

"VertexProgram": ''
	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_COLOR) in vec4 VColor;
	F_LOCATION(0) out vec4 Color;

	void main()
	{
		gl_Position = ProjectionMat * vec4(VPosition, 0, 1);
		Color = VColor;
	}
'',

"FragmentProgram": ''
	F_LOCATION(0) in vec4 Color;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		OutColor = Color;
	}
''