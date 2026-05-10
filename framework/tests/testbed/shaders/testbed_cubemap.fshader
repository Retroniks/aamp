"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ViewProjectionTransform;
		mat4 ModelTransform;
		vec4 LightDir;
		vec4 CameraPos;
		vec4 TexParams;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in vec3 VPosition;
	F_LOCATION(F_VATTRIB_NORMAL) in vec3 VNormal;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in vec2 VTexCoord0;

	F_LOCATION(0) out vec3 WorldPos;
	F_LOCATION(1) out vec3 WorldNormal;
	F_LOCATION(2) out vec2 TexCoord;

	void main()
	{
		vec4 wp = ModelTransform * vec4(VPosition, 1.0);
		gl_Position = ViewProjectionTransform * wp;
		WorldPos = wp.xyz;
		WorldNormal = mat3(ModelTransform) * VNormal;
		TexCoord = VTexCoord0;
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2DArray, Diffuse);
	F_SAMPLER(1, samplerCube, Environment);

	F_LOCATION(0) in vec3 WorldPos;
	F_LOCATION(1) in vec3 WorldNormal;
	F_LOCATION(2) in vec2 TexCoord;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		vec3 N = normalize(WorldNormal);
		vec3 L = normalize(LightDir.xyz);
		float NdotL = max(dot(N, L), 0.0);
		float Lighting = 0.15 + 0.85 * NdotL;

		vec4 Diffuse = texture(Diffuse, vec3(TexCoord, TexParams.x)) * Lighting;

		vec3 V = normalize(WorldPos - CameraPos.xyz);
		vec3 R = reflect(V, N);
		vec4 EnvColor = texture(Environment, R);

		OutColor = mix(Diffuse, EnvColor, 0.15);
	}
''
