// ----------------------------------------------------------------
// File: gui.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Flags": [
	"TILED",
	"GLYPH"
],

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjMat;
		vec4 Color;
	};
'',

"VertexShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
#ifdef TILED
	F_LOCATION(F_VATTRIB_TEXCOORD1) in uvec4 VTexCoord1;
	F_LOCATION(0) noperspective out vec2 TexCoord;
	F_LOCATION(1) out vec4 TextureRect;
#else
	F_LOCATION(0) noperspective out vec2 TexCoord;
#endif

	void main()
	{
		gl_Position = ProjMat * vec4(VPosition, 0, 1);
#ifdef TILED
		vec2 TexSize = vec2(textureSize(Sampler, 0));
		TexCoord = vec2(VTexCoord0) / TexSize;
		TextureRect.xy = vec2(VTexCoord1.xy) / TexSize;
		TextureRect.zw = (vec2(VTexCoord1.zw) - vec2(VTexCoord1.xy)) / TexSize;
#else
		TexCoord = vec2(VTexCoord0) / vec2(textureSize(Sampler, 0));
#endif
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

#ifdef TILED
	F_LOCATION(0) noperspective in vec2 TexCoord;
	F_LOCATION(1) in vec4 TextureRect;
#else
	F_LOCATION(0) noperspective in vec2 TexCoord;
#endif
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
#ifdef TILED
		vec2 UV = mod(TexCoord, TextureRect.zw) + TextureRect.xy;
#else
		vec2 UV = TexCoord;
#endif
#ifdef GLYPH
		// R8 glyph coverage atlas: coverage is baked with gamma, use .r as alpha
		float Coverage = textureLod(Sampler, UV, 0).r;

		if (Coverage < 0.0001)
			discard;

		OutColor = vec4(Color.rgb, Color.a * Coverage);
#else
		vec4 Sample = textureLod(Sampler, UV, 0) * Color;

		if (Sample.a < 0.0001)
			discard;

		OutColor = Sample;
#endif
	}
''