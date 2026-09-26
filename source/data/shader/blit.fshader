"Header": ''
	F_UNIFORM(0, ub0)
	{
		vec4 UVScale;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in vec3 VPosition;

	F_LOCATION(0) out vec2 TexCoord;

	void main()
	{
		gl_Position = vec4(VPosition.xy * 2.0 - 1.0, 0.0, 1.0);
		TexCoord = vec2(VPosition.x, 1.0 - VPosition.y);
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		OutColor = texture(Sampler, F_FRAMEBUFFER_UV(TexCoord) * UVScale.xy);
	}
''
