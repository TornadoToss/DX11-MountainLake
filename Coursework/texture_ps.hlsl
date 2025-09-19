// Texture pixel/fragment shader
// Basic fragment shader for rendering textured geometry
#include "Depth.hlsli"

cbuffer TexBuffer : register(b0)
{
	bool depthDebug;
	int3 pad;
}

// Texture and sampler registers
Texture2D texture0 : register(t0);
SamplerState Sampler0 : register(s0);

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

float4 main(InputType input) : SV_TARGET
{
	// Sample the pixel color from the texture using the sampler at this texture coordinate location.
	if (!depthDebug) return texture0.Sample(Sampler0, input.tex);
	
	// debug for perspective depth
	float depth = texture0.Sample(Sampler0, input.tex);
	float linDepth = linearizeDepth(depth) / 200.0f;
	return float4(linDepth, linDepth, linDepth, 1.0f);
}