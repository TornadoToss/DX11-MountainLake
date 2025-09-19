// Billboard vertex shader.
#include "Height.hlsli"
Texture2D texture0 : register(t0);
Texture2D texture1 : register(t1);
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
	float3 lightNorm : NORMAL;
	float scale : TEXCOORD0;
};

float GetScale(float2 uv)
{
	return (texture1.SampleLevel(sampler0, uv, 0).r * 0.75f) + 0.67f;
}

OutputType main(InputType input)
{
	OutputType output;

	// Pass the vertex position into the geometry shader.
	output.position = input.position;
	output.position.y = GetHeight(input.tex, texture0, sampler0);
	
	output.lightNorm = normalize(CalcNormal(input.tex, texture0, sampler0));
	
	output.scale = GetScale(input.tex);
    
	return output;
}
