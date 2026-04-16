// ----------------------------------------------------------------
// File: gui.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
		TexCoord = vec2(VTexCoord0) / vec2(textureSize(Sampler, 0));
	}
'',

"FragmentProgram": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) noperspective in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		vec4 Sample = textureLod(Sampler, TexCoord, 0) * Color;

		if (Sample.a < 0.0001)
			discard;

		OutColor = Sample;
	}
''