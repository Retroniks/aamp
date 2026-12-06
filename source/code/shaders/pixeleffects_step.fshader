// ----------------------------------------------------------------
// File: pixeleffects_step.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Flags": [
	"WATERFALL"
],

"Header": ''
	F_UNIFORM(0, ub0)
	{
		ivec4 Grid;				// width, height, number of magnitudes, random seed
		vec4 Params;			// decay, feed gain, spark energy, cell size
		vec4 Levels;			// channel pitch, left bar x, right bar x, bar width
		vec4 Magnitudes[32];	// Input magnitudes
	};
'',

"VertexShader": ''
	F_LOCATION(F_VATTRIB_POSITION) in vec3 VPosition;

	void main()
	{
		gl_Position = vec4(VPosition.xy * 2.0 - 1.0, 0.0, 1.0);
	}
'',

"FragmentShader": ''
	F_SAMPLER(0, sampler2D, Energy);

	F_LOCATION(0) out vec4 OutColor;

	const int FEED_ROWS = 2; // Must match FEED_ROWS in pixeleffects.cpp

	const float FIRE_MIX = 1.0 / 3.0;
	const float FIRE_FLICKER = 0.1;

	const float WATERFALL_START = 0.25;
	const float WATERFALL_END = 3.0;
	const float WATERFALL_POWER = 0.5;

	// Returns the PCG hash of a value (Jarzynski and Olano)
	uint PcgHash(uint Input)
	{
		uint State = Input * 747796405u + 2891336453u;
		uint Word = ((State >> ((State >> 28u) + 4u)) ^ State) * 277803737u;
		return (Word >> 22u) ^ Word;
	}

	// Returns an exact 24 bit random value in [0, 1) for a cell and salt
	float Random(ivec2 Cell, uint Salt)
	{
		uint h = PcgHash(uint(Cell.x) + PcgHash(uint(Cell.y) + PcgHash(uint(Grid.w) + Salt)));
		return float(h >> 8) * (1.0 / 16777216.0);
	}

	// Returns the energy of a cell clamped to the used grid
	float Fetch(int x, int y)
	{
		return texelFetch(Energy, ivec2(clamp(x, 0, Grid.x - 1), clamp(y, 0, Grid.y - 1)), 0).r;
	}

#ifdef WATERFALL
	// Returns the energy interpolated at a fractional row
	float FetchRow(int x, float y)
	{
		float Row = floor(y);
		return mix(Fetch(x, int(Row)), Fetch(x, int(Row) + 1), y - Row);
	}
#endif

	// Returns the spectrum interpolated under a column
	float GetSpectrum(int x)
	{
		float Position = (float(x) + 0.5) * float(Grid.z) / float(Grid.x) - 0.5;
		int i0 = clamp(int(floor(Position)), 0, Grid.z - 1);
		int i1 = min(i0 + 1, Grid.z - 1);
		float Bar0 = Magnitudes[i0 >> 2][i0 & 3];
		float Bar1 = Magnitudes[i1 >> 2][i1 & 3];
		return mix(Bar0, Bar1, clamp(Position - float(i0), 0.0, 1.0));
	}

	// Returns the channel level under a column, 0 outside the bars
	float GetLevel(int x)
	{
		float Position = (float(x) + 0.5) * Params.w;
		int iChannel = int(Position / Levels.x);
		float Local = Position - float(iChannel) * Levels.x;

		int iLevel = iChannel * 2;
		if (Local >= Levels.z && Local < Levels.z + Levels.w)
			iLevel++;
		else if (Local < Levels.y || Local >= Levels.y + Levels.w)
			return 0.0;

		return iLevel < Grid.z ? Magnitudes[iLevel >> 2][iLevel & 3] : 0.0;
	}

	void main()
	{
		ivec2 Cell = ivec2(gl_FragCoord.xy);
		float Value = 0.0;

		if (Cell.x < Grid.x && Cell.y < Grid.y)
		{
#ifdef WATERFALL
			bool bFeed = Cell.y < FEED_ROWS;
#else
			bool bFeed = Cell.y >= Grid.y - FEED_ROWS;
#endif

			if (bFeed)
			{
				// A feed cell is lit at random, with a chance from the magnitude
				float Magnitude = Grid.z > 0 ? (Levels.x > 0.0 ? GetLevel(Cell.x) : GetSpectrum(Cell.x)) : 0.0;
				float Chance = clamp(Magnitude * Params.y, 0.0, 1.0);
				Value = Random(Cell, 0u) < Chance ? Params.z : 0.0;
			}
			else
			{
#ifdef WATERFALL
				float Fall = mix(WATERFALL_START, WATERFALL_END, pow(float(Cell.y - FEED_ROWS) / float(max(Grid.y - FEED_ROWS - 1, 1)), WATERFALL_POWER));
				float Sum =
					0.04 * FetchRow(Cell.x - 1, float(Cell.y) - Fall) +
					0.34 * FetchRow(Cell.x, float(Cell.y) - Fall) +
					0.04 * FetchRow(Cell.x + 1, float(Cell.y) - Fall) +
					0.28 * FetchRow(Cell.x, float(Cell.y) - 2.0 * Fall) +
					0.18 * FetchRow(Cell.x, float(Cell.y) - 3.0 * Fall) +
					0.12 * FetchRow(Cell.x, float(Cell.y) - 4.0 * Fall);
				Value = max(Sum - Params.x * 2.0 * Random(Cell, 1u), 0.0);
#else
				float aSource[4] = float[4](Fetch(Cell.x - 1, Cell.y + 1), Fetch(Cell.x, Cell.y + 1), Fetch(Cell.x + 1, Cell.y + 1), Fetch(Cell.x, Cell.y + 2));
				float Average = (aSource[0] + aSource[1] + aSource[2] + aSource[3]) * 0.25;
				float Sum = mix(Average, aSource[int(Random(Cell, 2u) * 4.0)], FIRE_MIX);
				float Flicker = 1.0 + FIRE_FLICKER * (2.0 * Random(Cell, 3u) - 1.0);
				Value = max(Sum * Flicker - Params.x * 2.0 * Random(Cell, 1u), 0.0);
#endif
			}
		}

		OutColor = vec4(Value, 0.0, 0.0, 1.0);
	}
''
