// ----------------------------------------------------------------
// File: pixeleffects.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjMat;
		vec4 Color;
	};
'',

"VertexShader": ''
	F_SAMPLER(0, sampler2D, Energy);

	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
	F_LOCATION(0) noperspective out vec2 TexCoord;

	void main()
	{
		gl_Position = ProjMat * vec4(VPosition, 0, 1);
		TexCoord = vec2(VTexCoord0) / vec2(textureSize(Energy, 0));
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Energy);
	F_SAMPLER(1, sampler2D, Palette);

	F_LOCATION(0) noperspective in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		// The energy picks one of the 256 palette entries
		float Value = clamp(textureLod(Energy, TexCoord, 0).r, 0.0, 1.0);
		vec4 Sample = textureLod(Palette, vec2((floor(Value * 255.0 + 0.5) + 0.5) / 256.0, 0.5), 0) * Color;

		if (Sample.a < 0.0001)
			discard;

		OutColor = Sample;
	}
''
