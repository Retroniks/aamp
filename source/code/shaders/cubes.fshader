// ----------------------------------------------------------------
// File: cubes.fshader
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
		vec4 Params;	// time in seconds, width, height, unused
		vec4 Colors[4];	// Palette from low to high in linear color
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

	// Camera
	const float CAMERA_PITCH = 0.6;								// Angle down from the horizon in radians
	const float CAMERA_HEIGHT = 3.5;							// Height above the floor in cells
	const float CAMERA_FOV = 0.75;								// Tangent of half the view on the shorter side
	const float CAMERA_YAW = 0.6;								// Centre of the swing in radians
	const float CAMERA_SWING = 1.2;								// Swing to each side in radians
	const float CAMERA_SWING_SPEED = 0.25;						// Swing speed in radians per second
	const float PAN_ANGLE = 0.6;								// Pan direction in radians
	const float PAN_SPEED = 1.2;								// Pan speed in cells per second

	// Cubes
	const float GROW_TIME = 0.75;								// Seconds the cubes take to grow out of the floor
	const float RIM_WIDTH = 0.06;								// Width of the darker rim on the top faces in cells
	const float FADE_START = 8.0;								// Distance where the cubes start to fade out
	const float FADE_END = 15.0;								// Distance where the cubes are gone
	const int MAX_STEPS = 48;									// Most cells a ray crosses

	// Wind
	const vec2 WIND = vec2(0.8, 0.6);							// Wind direction as a unit vector
	const float WAVE_HEIGHT = 0.6;								// Height the waves add and take away
	const float WAVE_FREQUENCY = 0.6;							// Wave phase in radians per cell along the wind
	const float WAVE_SPEED = 2.0;								// Wave phase in radians per second
	const float WAVE_BEND = 1.5;								// Bend of the wave fronts in radians
	const float WAVE_BEND_FREQUENCY = 0.3;						// Bend phase in radians per cell across the wind
	const float GUST_STRENGTH = 0.4;							// Part of the wave height that the gusts swell
	const vec2 GUST_FREQUENCY = vec2(0.15, 0.2);				// Gust phase in radians per cell along and across the wind
	const float GUST_SPEED = 0.5;								// Gust phase in radians per second
	const float RIPPLE_HEIGHT = 0.15;							// Height the ripples add and take away
	const vec2 RIPPLE_FREQUENCY = vec2(1.7, 0.9);				// Ripple phase in radians per cell along and across the wind
	const float RIPPLE_SPEED = 3.1;								// Ripple phase in radians per second
	const float MAX_HEIGHT = 1.0 + WAVE_HEIGHT + RIPPLE_HEIGHT;	// Tallest cube, where the rays start to march

	// Image
	const float VIGNETTE_POWER = 0.5;							// Lower keeps the alpha up closer to the edges

	// Height of the cube on a cell up to MAX_HEIGHT or 0 for an empty cell
	float CubeHeight(vec2 Cell)
	{
		if (mod(Cell.x + Cell.y, 2.0) > 0.5)
			return 0.0;

		float Time = Params.x;

		// Cell position along and across the wind
		vec2 WindCell = vec2(dot(Cell, WIND), dot(Cell, vec2(-WIND.y, WIND.x)));

		// Waves roll along the wind like over grass with bent fronts and gusts that swell their strength
		float Gust = 1.0 - GUST_STRENGTH + GUST_STRENGTH * sin(dot(WindCell, GUST_FREQUENCY) - Time * GUST_SPEED);
		float Wave = sin(WindCell.x * WAVE_FREQUENCY - Time * WAVE_SPEED + sin(WindCell.y * WAVE_BEND_FREQUENCY) * WAVE_BEND) * Gust;
		float Ripple = sin(dot(WindCell, RIPPLE_FREQUENCY) - Time * RIPPLE_SPEED);

		return (1.0 + Wave * WAVE_HEIGHT + Ripple * RIPPLE_HEIGHT) * smoothstep(0.0, GROW_TIME, Time);
	}

	// Color of the cubes on every other checker cell seen along a ray with z up
	vec4 Trace(vec3 Origin, vec3 Dir)
	{
		// Rays at or above the horizon see nothing
		if (Dir.z > -0.001)
			return vec4(0.0);

		// March starts where the ray comes down to the tallest cube
		float t = max((Origin.z - MAX_HEIGHT - 0.01) / -Dir.z, 0.0);
		vec3 Start = Origin + Dir * t;
		vec2 Cell = floor(Start.xy);
		vec2 CellStep = sign(Dir.xy);
		vec2 Delta = 1.0 / max(abs(Dir.xy), vec2(0.000001));
		vec2 Next = t + mix(Start.xy - Cell, Cell + 1.0 - Start.xy, step(0.0, Dir.xy)) * Delta;
		bool bSideX = false;

		vec4 Result = vec4(Colors[0].rgb, 0.0);
		for (int i = 0; i < MAX_STEPS && t < FADE_END; i++)
		{
			float Height = CubeHeight(Cell);
			float EnterZ = Origin.z + Dir.z * t;
			if (EnterZ < Height)
			{
				// Sides fade to transparent towards the floor
				Result = mix(vec4(Colors[0].rgb, 0.0), bSideX ? Colors[2] : Colors[1], EnterZ / Height);
				break;
			}

			// Ray comes down on the top or the floor before it leaves the cell
			float TopT = (Origin.z - Height) / -Dir.z;
			if (TopT <= min(Next.x, Next.y))
			{
				// Top face with a darker rim so neighbouring cubes stay apart
				if (Height > 0.0)
				{
					vec2 Fraction = Origin.xy + Dir.xy * TopT - Cell;
					vec2 Edge = min(Fraction, 1.0 - Fraction);
					Result = mix(Colors[2], Colors[3], smoothstep(0.0, RIM_WIDTH, min(Edge.x, Edge.y)));
				}
				t = TopT;
				break;
			}

			bSideX = Next.x < Next.y;
			if (bSideX)
			{
				t = Next.x;
				Next.x += Delta.x;
				Cell.x += CellStep.x;
			}
			else
			{
				t = Next.y;
				Next.y += Delta.y;
				Cell.y += CellStep.y;
			}
		}

		// Distant cubes fade out
		Result.a *= 1.0 - smoothstep(FADE_START, FADE_END, t);

		return Result;
	}

	void main()
	{
		// Locals are not const because of GLSL 3.30
		float Time = Params.x;
		vec2 Size = Params.yz;

		// Camera swings around the point it looks at on the floor while that point pans
		float Yaw = CAMERA_YAW + sin(Time * CAMERA_SWING_SPEED) * CAMERA_SWING;
		vec3 Forward = vec3(sin(Yaw) * cos(CAMERA_PITCH), cos(Yaw) * cos(CAMERA_PITCH), -sin(CAMERA_PITCH));
		vec3 Right = vec3(cos(Yaw), -sin(Yaw), 0.0);
		vec3 Up = cross(Right, Forward);
		vec3 Target = vec3(sin(PAN_ANGLE), cos(PAN_ANGLE), 0.0) * Time * PAN_SPEED;
		vec3 Origin = Target - Forward * (CAMERA_HEIGHT / sin(CAMERA_PITCH));

		// Four samples on a rotated grid smooth the cube edges
		vec2 Offsets[4] = vec2[4](vec2(0.125, 0.375), vec2(0.375, -0.125), vec2(-0.125, -0.375), vec2(-0.375, 0.125));
		vec4 Sum = vec4(0.0);
		for (int i = 0; i < 4; i++)
		{
			// Point from the centre with the shorter side from -1 to 1 and y up
			vec2 Point = (Position + Offsets[i] - Size * 0.5) / (min(Size.x, Size.y) * 0.5) * vec2(1.0, -1.0);
			vec4 Sample = Trace(Origin, normalize(Forward + (Point.x * Right + Point.y * Up) * CAMERA_FOV));
			Sum += vec4(Sample.rgb * Sample.a, Sample.a);
		}

		// Vignette fades the alpha to 0 at the edges
		vec2 Uv = Position / Size;
		float Vignette = pow(16.0 * Uv.x * Uv.y * (1.0 - Uv.x) * (1.0 - Uv.y), VIGNETTE_POWER);

		// Colors are averaged by their alpha so transparent samples add no dark fringe
		OutColor = vec4(Sum.rgb / max(Sum.a, 0.0001), Sum.a * 0.25 * Vignette) * Color;
	}
''
