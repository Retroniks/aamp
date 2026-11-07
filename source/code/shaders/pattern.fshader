// ----------------------------------------------------------------
// File: pattern.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Header": ''
	F_UNIFORM(0, ub0)
	{
		mat4 ProjMat;
		vec4 Color;
	};

	F_UNIFORM(1, ub1)
	{
		ivec4 Grid;
		ivec4 Rows;
		ivec4 Groups;
		ivec4 FieldEnds;
		vec4 BorderShade;
		vec4 FillShade;
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in ivec2 VPosition;
	F_LOCATION(F_VATTRIB_TEXCOORD0) in uvec2 VTexCoord0;
	F_LOCATION(0) noperspective out vec2 Position;

	void main()
	{
		gl_Position = ProjMat * vec4(VPosition, 0, 1);
		Position = vec2(VTexCoord0);
	}
'',

"FragmentShader": ''
	F_LOCATION(0) noperspective in vec2 Position;
	F_LOCATION(0) out vec4 OutColor;

	void main()
	{
		// The locals are not const because of GLSL 3.30
		ivec2 Pixel = ivec2(Position);
		int PatternPosition = Pixel.y - Rows.x;

		// Reject negative positions before integer division and remainder
		if (Pixel.y < Grid.y || PatternPosition < 0)
			discard;

		// The rows of a group overlap by a border and the last group may be partial
		int Group = PatternPosition / Groups.y;
		int nGroupRows = min(Groups.x, Rows.w - Group * Groups.x);
		int GroupPosition = PatternPosition % Groups.y;
		if (nGroupRows <= 0 || GroupPosition >= (nGroupRows - 1) * Rows.y + Rows.z)
			discard;

		// The bottom border of the last row in a group lies past its step
		int y = GroupPosition - min(GroupPosition / Rows.y, nGroupRows - 1) * Rows.y;

		bool bGutter = Pixel.x < Grid.x;
		int x = bGutter ? Pixel.x : Pixel.x - Grid.x;
		int Width = bGutter ? Grid.x : FieldEnds.w;
		if (x >= Width)
			discard;

		bool bBorder = x < Grid.w || x >= Width - Grid.w || y < Grid.w || y >= Rows.z - Grid.w;

		// The separators between the fields of a cell are as wide as its border and stop short of its top and bottom
		if (!bBorder && !bGutter && y >= Grid.z && y < Rows.z - Grid.z)
		{
			// A negative offset wraps to a large unsigned value, so one compare tests both sides of a separator
			ivec3 Offset = ivec3(x) - FieldEnds.xyz + Grid.w / 2;
			bBorder = any(lessThan(uvec3(Offset), uvec3(Grid.w)));
		}

		OutColor = (bBorder ? BorderShade : FillShade) * Color;
	}
''
