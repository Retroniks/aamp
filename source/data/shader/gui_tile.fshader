// ----------------------------------------------------------------
// File: gui_tile.fshader
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

"Outputs": {
	"OutColor": int "0"
},

"Samplers": {
	"Sampler": int "0"
},

"Header": ''
	uniform ub0
	{
		mat4 ProjMat;
		vec4 Color;
	};
'',

"VertexProgram": ''
	uniform sampler2D Sampler;

	in vec4 VPosition;
	in vec2 VTexCoord0;
	noperspective out vec2 TexCoordVS;

	void main()
	{
		gl_Position = ProjMat * VPosition;
		TexCoordVS = VTexCoord0 / textureSize(Sampler, 0);
	}
'',

"GeometryProgram": ''
	layout(triangles) in;
	layout(triangle_strip, max_vertices = 3) out;

	uniform sampler2D Sampler;

	noperspective in vec2 TexCoordVS[];
	out vec4 TextureRect;

	void main()
	{
		TextureRect.xy = TexCoordVS[0];
		TextureRect.zw = max(TexCoordVS[1] - TexCoordVS[0], TexCoordVS[2] - TexCoordVS[0]);

		gl_Position = gl_in[0].gl_Position;
		EmitVertex();

		gl_Position = gl_in[1].gl_Position;
		EmitVertex();

		gl_Position = gl_in[2].gl_Position;
		EmitVertex();

		EndPrimitive();
	}
'',

"FragmentProgram": ''
	uniform sampler2D Sampler;

	in vec4 TextureRect;

	out vec4 OutColor;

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