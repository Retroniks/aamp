// ----------------------------------------------------------------
// File: pixeleffect_step.fshader
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

"Flags": [
	"WATERFALL"
],

"Header": ''
	F_UNIFORM(0, ub0)
	{
		// Used width and height in cells, number of magnitudes and the random seed of the step
		ivec4 Grid;
		// Decay per row, feed gain, spark energy and cell size in pixels
		vec4 Params;
		// Channel pitch, left bar x, right bar x and bar width in pixels, a pitch of 0 spreads the magnitudes over the width
		vec4 Levels;
		// Spectrum bars or channel levels, four per vector
		vec4 Magnitudes[32];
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

	// Returns the PCG hash of a value (Jarzynski and Olano)
	uint PcgHash(uint Input)
	{
		uint State = Input * 747796405u + 2891336453u;
		uint Word = ((State >> ((State >> 28u) + 4u)) ^ State) * 277803737u;
		return (Word >> 22u) ^ Word;
	}

	// Returns a random value in [0, 1) for a cell, the step seed and a salt, from the top 24 bits so every value is exact
	float Random(ivec2 Cell, uint Salt)
	{
		uint h = PcgHash(uint(Cell.x) + PcgHash(uint(Cell.y) + PcgHash(uint(Grid.w) + Salt)));
		return float(h >> 8) * (1.0 / 16777216.0);
	}

	// Returns the energy of a cell with the column and row clamped to the used grid
	float Fetch(int x, int y)
	{
		return texelFetch(Energy, ivec2(clamp(x, 0, Grid.x - 1), clamp(y, 0, Grid.y - 1)), 0).r;
	}

#ifdef WATERFALL
	const float FALL_START = 0.25;
	const float FALL_END = 3.0;
	const float FALL_POWER = 0.5;

	// Returns the energy at a fractional row, interpolated between the two rows
	float FetchRow(int x, float y)
	{
		float Row = floor(y);
		return mix(Fetch(x, int(Row)), Fetch(x, int(Row) + 1), y - Row);
	}
#endif

	// Returns the spectrum bar under a column, interpolated between the bars that are spread over the width
	float GetSpectrum(int x)
	{
		float Position = (float(x) + 0.5) * float(Grid.z) / float(Grid.x) - 0.5;
		int i0 = clamp(int(floor(Position)), 0, Grid.z - 1);
		int i1 = min(i0 + 1, Grid.z - 1);
		float Bar0 = Magnitudes[i0 >> 2][i0 & 3];
		float Bar1 = Magnitudes[i1 >> 2][i1 & 3];
		return mix(Bar0, Bar1, clamp(Position - float(i0), 0.0, 1.0));
	}

	// Returns the channel level under a column, which is only under the left and right bar of a channel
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
		// Row 0 is the top of the grid, both when the step writes it and when the canvas samples it
		ivec2 Cell = ivec2(gl_FragCoord.xy);
		float Value = 0.0;

		if (Cell.x < Grid.x && Cell.y < Grid.y)
		{
			// The feed rows match FEED_ROWS in pixeleffect.cpp, which paints them outside the view
#ifdef WATERFALL
			bool bFeed = Cell.y < 2;
#else
			bool bFeed = Cell.y >= Grid.y - 2;
#endif

			if (bFeed)
			{
				// Each feed cell is lit or dark at random, the magnitude under it sets the chance of lit
				float Magnitude = Grid.z > 0 ? (Levels.x > 0.0 ? GetLevel(Cell.x) : GetSpectrum(Cell.x)) : 0.0;
				float Chance = clamp(Magnitude * Params.y, 0.0, 1.0);
				Value = Random(Cell, 0u) < Chance ? Params.z : 0.0;
			}
			else
			{
#ifdef WATERFALL
				// The speed grows with the distance from the feed and the kernel stretches with it
				float Fall = mix(FALL_START, FALL_END, pow(float(Cell.y - 2) / float(max(Grid.y - 3, 1)), FALL_POWER));
				float Sum = 0.04 * FetchRow(Cell.x - 1, float(Cell.y) - Fall) + 0.34 * FetchRow(Cell.x, float(Cell.y) - Fall) + 0.04 * FetchRow(Cell.x + 1, float(Cell.y) - Fall)
					+ 0.28 * FetchRow(Cell.x, float(Cell.y) - 2.0 * Fall) + 0.18 * FetchRow(Cell.x, float(Cell.y) - 3.0 * Fall) + 0.12 * FetchRow(Cell.x, float(Cell.y) - 4.0 * Fall);
				Value = max(Sum - Params.x * 2.0 * Random(Cell, 1u), 0.0);
#else
				// The energy rises from the three cells below and the cell two below, decaying by a random amount around the decay per row
				float Sum = Fetch(Cell.x - 1, Cell.y + 1) + Fetch(Cell.x, Cell.y + 1) + Fetch(Cell.x + 1, Cell.y + 1) + Fetch(Cell.x, Cell.y + 2);
				Value = max(Sum * 0.25 - Params.x * 2.0 * Random(Cell, 1u), 0.0);
#endif
			}
		}

		OutColor = vec4(Value, 0.0, 0.0, 1.0);
	}
''
