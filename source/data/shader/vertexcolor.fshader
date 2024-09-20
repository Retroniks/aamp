// ----------------------------------------------------------------
// File: vertexcolor.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Outputs": {
	"OutColor": int "0"
},

"Header": ''
	uniform ub0
	{
		mat4 ProjectionMat;
	};
'',

"VertexProgram": ''
	in vec4 VPosition;
	in vec4 VColor;
	out vec4 Color;

	void main()
	{
		gl_Position = ProjectionMat * VPosition;
		Color = VColor;
	}
'',

"FragmentProgram": ''
	in vec4 Color;
	out vec4 OutColor;

	void main()
	{
		OutColor = Color;
	}
''