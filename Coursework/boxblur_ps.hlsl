// Box blur pixel/fragment shader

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
	float4 colour = float4(0.0f, 0.0f, 0.0f, 0.0f);
	
	// Determine the gap between sampled texels
	float texelWidth = (1.0f / screenSize.x) * blursep;
	float texelHeight = (1.0f / screenSize.y) * blursep;

	// Sample every pixel in a ((blurSize * 2) + 1) radius
	for (int i = -blursize; i <= blursize; i++)
	{
		for (int j = -blursize; j <= blursize; j++)
		{
			colour += texture0.Sample(Sampler0, input.tex + float2(i * texelWidth, j * texelHeight));
		}
	}

	// Divide by total samples to avoid brightening
	colour /= pow((blursize * 2) + 1, 2);
	colour.a = 1.0f;
	return colour;
}