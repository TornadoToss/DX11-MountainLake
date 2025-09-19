#include "Height.hlsli"

Texture2D heightmap : register(t0);
SamplerState sampler0 : register(s0);

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
};

cbuffer DepthInfoBuffer : register(b1)
{
	bool doHeightmap;
	int3 pad;
};

struct InputType
{
    float4 position : POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

struct OutputType
{
    float4 position : SV_POSITION;
    float4 depthPosition : TEXCOORD0;
};

OutputType main(InputType input)
{
    OutputType output;
    
    // Displace vertices if a heightmap texture is provided
	if (doHeightmap) input.position.y = GetHeight(input.tex, heightmap, sampler0);
    
    // Calculate the position of the vertex against the world, view, and projection matrices.
    output.position = mul(input.position, worldMatrix);
    output.position = mul(output.position, viewMatrix);
    output.position = mul(output.position, projectionMatrix);

    // Store the position value in a second input value for depth value calculations.
	output.depthPosition = mul(input.position, worldMatrix);
	
    return output;
}