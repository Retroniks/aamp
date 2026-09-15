// ----------------------------------------------------------------
// File: compute_texture.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in vec3 VPosition;

	F_LOCATION(0) out vec2 TexCoord;

	void main()
	{
		gl_Position = vec4(vec2(0.55) + VPosition.xy * 0.4, 0.0, 1.0);
		TexCoord = vec2(VPosition.x, 1.0 - VPosition.y);
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		float Value = textureLod(Sampler, F_FRAMEBUFFER_UV(TexCoord), 1.0).r;
		OutColor = vec4(Value, 1.0 - Value, 0.35 + Value * 0.65, 1.0);
	}
''
