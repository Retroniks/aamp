// ----------------------------------------------------------------
// File: vu.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Outputs": {
	"OutColor": int "0"
},

"Samplers": {
	"Sampler": int "0"
},

"Header": ''
	uniform ub0
	{
		mat4 ProjMat;
		vec4 Color;
	};
'',

"VertexProgram": ''
	uniform sampler2D Sampler;

	in vec4 VPosition;
	in vec2 VTexCoord0;
	noperspective out vec2 TexCoord;

	void main()
	{
		gl_Position = ProjMat * VPosition;
		TexCoord = VTexCoord0;
	}
'',

"FragmentProgram": ''
	uniform sampler2D Sampler;

	noperspective in vec2 TexCoord;
	out vec4 OutColor;

	void main()
	{
		OutColor = Color;

		OutColor *= mod(gl_FragCoord.y, 2.0) < 1.0 ? 0.5 : 1.0;
		OutColor *= mod(gl_FragCoord.x, 2.0) < 1.0 ? 0.5 : 1.0;

		OutColor *= 1.0 - length(TexCoord - vec2(0.5, 0.5));
		OutColor *= 1.75;
	}
''