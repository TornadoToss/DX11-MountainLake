// Dilation pixel shader

// Texture and sampler registers
Texture2D texture0 : register(t0);
SamplerState Sampler0 : register(s0);

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
};

cbuffer ScreenInfoBuffer : register(b0)
{
	int2 screenSize;
	int blursize;
	float blursep;
};

float4 main(InputType input) : SV_TARGET
{
	const float minthres = 0.1f;
	const float maxthres = 0.5f;
	
	float4 pixelColour = texture0.Sample(Sampler0, input.tex);
	
	// Determine the gap between sampled texels
	float texelWidth = (1.0f / screenSize.x) * blursep;
	float texelHeight = (1.0f / screenSize.y) * blursep;
	
	// Initialise values for the brightest luminance of any pixel, and the colour of that pixel
	float brightestGrey = 0.0f;
	float4 brightestColour = pixelColour;

	// Loop through surrounding texels
	for (int i = -blursize; i <= blursize; i++)
	{
		for (int j = -blursize; j <= blursize; j++)
		{
			// Circular texel radius
			if (!(distance(float2(i, j), float2(0, 0)) <= blursize))
			{
				continue;
			}
			float4 colour = texture0.Sample(Sampler0, input.tex + float2(i * texelWidth, j * texelHeight));
			
			// Convert to greyscale with luminosity algorithm
			float grey = dot(colour.rgb, float3(0.21, 0.72, 0.07));
			
			// Store the pixel's luminance and colour values if it's greater than any we've found so far
			if (grey > brightestGrey)
			{
				brightestGrey = grey;
				brightestColour = colour;
			}
		}
	}
	
	// If the greyscale brightest colour is brighter than the minimum threshold, lerp this
	// pixel's colour with the original
	return lerp(pixelColour, brightestColour, smoothstep(minthres, maxthres, brightestGrey));
}