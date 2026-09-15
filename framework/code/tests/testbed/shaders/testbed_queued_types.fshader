"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ViewProjectionTransform;
		mat4 ModelTransform;
		vec4 LightDir;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in vec3 VPosition;
	F_LOCATION(F_VATTRIB_NORMAL) in vec3 VNormal;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in vec2 VTexCoord0;

	F_LOCATION(0) out vec2 TexCoord;

	void main()
	{
		gl_Position = ViewProjectionTransform * ModelTransform * vec4(VPosition, 1.0);
		TexCoord = VTexCoord0;
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, FloatTexture);
	F_SAMPLER(1, sampler3D, VolumeTexture);

	F_LOCATION(0) in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		float FloatValue = texture(FloatTexture, TexCoord).r;
		vec4 VolumeValue = texture(VolumeTexture, vec3(TexCoord, 0.5));
		OutColor = mix(vec4(FloatValue, FloatValue, FloatValue, 1.0), VolumeValue, 0.5);
	}
''
