// ----------------------------------------------------------------
// File: vertexcolor_srgb.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjectionTransform;
		vec4 Color;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_COLOR) in vec4 VColor;
	F_LOCATION(0) out vec4 VertexColor;

	float ConvertSRGBToLinear(float Value)
	{
		Value = max(Value, 0.0);
		return Value <= 0.04045 ? Value / 12.92 : pow((Value + 0.055) / 1.055, 2.4);
	}

	void main()
	{
		gl_Position = ProjectionTransform * vec4(VPosition, 0, 1);
		// Vertex colors are sRGB encoded, the constant color is already linear
		VertexColor = vec4(ConvertSRGBToLinear(VColor.r), ConvertSRGBToLinear(VColor.g), ConvertSRGBToLinear(VColor.b), VColor.a);
	}
'',

"FragmentShader": ''
	F_LOCATION(0) in vec4 VertexColor;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		OutColor = VertexColor * Color;
	}
''
