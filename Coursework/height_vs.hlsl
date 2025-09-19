// Tessellation vertex shader.
// Manipulates control points
// Pass forward data, strip out some values not required for example.
#include "Height.hlsli"
Texture2D texture0 : register(t0);
SamplerState sampler0 : register(s0);

struct InputType
{
    float3 position : POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

struct OutputType
{
	float3 position : POSITION;
	float2 tex : TEXCOORD0;
};

OutputType main(InputType input)
{
    OutputType output;

	// Pass the vertex position into the hull shader.
    output.position = input.position;
    // Displace vertex here (important for accurate distance-based tessellation)
	output.position.y = GetHeight(input.tex, texture0, sampler0);
    
	output.tex = input.tex;
    
    return output;
}
