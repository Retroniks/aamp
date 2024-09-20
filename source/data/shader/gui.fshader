// ----------------------------------------------------------------
// File: gui.fshader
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
		TexCoord = VTexCoord0 / textureSize(Sampler, 0);
	}
'',

"FragmentProgram": ''
	uniform sampler2D Sampler;

	noperspective in vec2 TexCoord;
	out vec4 OutColor;

	void main()
	{
		vec4 Sample = textureLod(Sampler, TexCoord, 0) * Color;

		if (Sample.a < 0.0001)
			discard;

		OutColor = Sample;
	}
''