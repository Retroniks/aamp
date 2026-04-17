// ----------------------------------------------------------------
// File: vu.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Flags": [
	"SPECTRUM"
],

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjMat;
		vec4 Color;
	};
'',

"VertexProgram": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
	F_LOCATION(0) noperspective out vec2 TexCoord;

	void main()
	{
		gl_Position = ProjMat * vec4(VPosition, 0, 1);
		TexCoord = vec2(VTexCoord0);
	}
'',

"FragmentProgram": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) noperspective in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		OutColor = Color;
#ifdef SPECTRUM
		OutColor.a *= mod(TexCoord.y, 3.0) < 2.0 ? 1.0 : 0.25;
#else
		OutColor.a *= mod(TexCoord.x, 3.0) < 2.0 ? 1.0 : 0.25;
		OutColor.a *= mod(TexCoord.y, 3.0) < 2.0 ? 1.0 : 0.25;
#endif
	}
''