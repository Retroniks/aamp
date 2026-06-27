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

	F_LOCATION(0) out vec3 WorldNormal;
	F_LOCATION(1) out vec2 TexCoord;

	void main()
	{
		vec4 WorldPos = ModelTransform * vec4(VPosition, 1.0);
		gl_Position = ViewProjectionTransform * WorldPos;
		WorldNormal = mat3(ModelTransform) * VNormal;
		TexCoord = VTexCoord0;
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Sampler);

	F_LOCATION(0) in vec3 WorldNormal;
	F_LOCATION(1) in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		vec3 N = normalize(WorldNormal);
		vec3 L = normalize(LightDir.xyz);
		float NdotL = max(dot(N, L), 0.0);
		float Lighting = 0.15 + 0.85 * NdotL;

		vec4 TexColor = texture(Sampler, TexCoord);
		OutColor = vec4(TexColor.rgb * Lighting, 1.0);
	}
''