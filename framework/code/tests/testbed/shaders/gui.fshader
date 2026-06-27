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
		mat4 ProjectionTransform;
		vec4 Color;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
	F_LOCATION(0) noperspective out vec2 TexCoord;

	void main()
	{
		gl_Position = ProjectionTransform * vec4(VPosition, 0, 1);
		TexCoord = vec2(VTexCoord0);
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) noperspective in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		vec2 UV = TexCoord / vec2(textureSize(Sampler, 0));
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