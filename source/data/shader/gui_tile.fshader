// ----------------------------------------------------------------
// File: gui_tile.fshader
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

	F_LOCATION(F_VATTRIB_POSITION)  in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
	F_LOCATION(F_VATTRIB_TEXCOORD1) in uvec4 VTexCoord1;
	F_LOCATION(0) out vec4 TextureRect;

	void main()
	{
		gl_Position = ProjMat * vec4(VPosition, 0, 1);
		vec2 TexSize = vec2(textureSize(Sampler, 0));
		TextureRect.xy = vec2(VTexCoord1.xy) / TexSize;
		TextureRect.zw = (vec2(VTexCoord1.zw) - vec2(VTexCoord1.xy)) / TexSize;
	}
'',

"FragmentProgram": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) in vec4 TextureRect;

	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		vec2 TexCoord = vec2(gl_FragCoord.x, -gl_FragCoord.y) / textureSize(Sampler, 0);
		TexCoord = mod(TexCoord, TextureRect.zw) + TextureRect.xy;

		vec4 Sample = textureLod(Sampler, TexCoord, 0) * Color;

		if (Sample.a < 0.0001)
			discard;

		OutColor = Sample;
	}
''