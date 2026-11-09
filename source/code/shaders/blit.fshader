"Header": ''
	F_UNIFORM(0, ub0)
	{
		vec4 UVScaleAndHue;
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

	// RGB/HSL conversion adapted from Romain Dura, Photoshop & misc math
	// http://blog.mouaif.org/?p=94
	vec3 RGBToHSL(vec3 Color)
	{
		float MinColor = min(min(Color.r, Color.g), Color.b);
		float MaxColor = max(max(Color.r, Color.g), Color.b);
		float Delta = MaxColor - MinColor;
		vec3 HSL = vec3(0.0, 0.0, (MaxColor + MinColor) / 2.0);

		if (Delta != 0.0)
		{
			HSL.y = HSL.z < 0.5 ? Delta / (MaxColor + MinColor) : Delta / (2.0 - MaxColor - MinColor);
			vec3 DeltaRGB = ((vec3(MaxColor) - Color) / 6.0 + vec3(Delta / 2.0)) / Delta;

			if (Color.r == MaxColor)
				HSL.x = DeltaRGB.b - DeltaRGB.g;
			else if (Color.g == MaxColor)
				HSL.x = 1.0 / 3.0 + DeltaRGB.r - DeltaRGB.b;
			else
				HSL.x = 2.0 / 3.0 + DeltaRGB.g - DeltaRGB.r;

			HSL.x = fract(HSL.x);
		}

		return HSL;
	}

	float HueToRGB(float F1, float F2, float Hue)
	{
		Hue = fract(Hue);
		if (6.0 * Hue < 1.0)
			return F1 + (F2 - F1) * 6.0 * Hue;
		else if (2.0 * Hue < 1.0)
			return F2;
		else if (3.0 * Hue < 2.0)
			return F1 + (F2 - F1) * (2.0 / 3.0 - Hue) * 6.0;
		else
			return F1;
	}

	vec3 HSLToRGB(vec3 HSL)
	{
		if (HSL.y == 0.0)
			return vec3(HSL.z);

		float F2 = HSL.z < 0.5 ? HSL.z * (1.0 + HSL.y) : HSL.z + HSL.y - HSL.y * HSL.z;
		float F1 = 2.0 * HSL.z - F2;

		return vec3(HueToRGB(F1, F2, HSL.x + 1.0 / 3.0), HueToRGB(F1, F2, HSL.x), HueToRGB(F1, F2, HSL.x - 1.0 / 3.0));
	}

	vec3 LinearToSRGB(vec3 Color)
	{
		return mix(Color * 12.92, 1.055 * pow(Color, vec3(1.0 / 2.4)) - 0.055, greaterThan(Color, vec3(0.0031308)));
	}

	vec3 SRGBToLinear(vec3 Color)
	{
		return mix(Color / 12.92, pow((Color + 0.055) / 1.055, vec3(2.4)), greaterThan(Color, vec3(0.04045)));
	}

	void main()
	{
		OutColor = texture(Sampler, F_FRAMEBUFFER_UV(TexCoord) * UVScaleAndHue.xy);

		if (UVScaleAndHue.z != 0.0)
		{
			// The framebuffer sample is linear, HSL operates on sRGB
			vec3 HSL = RGBToHSL(LinearToSRGB(OutColor.rgb));
			HSL.x = fract(HSL.x + UVScaleAndHue.z);
			OutColor.rgb = SRGBToLinear(HSLToRGB(HSL));
		}
	}
''
