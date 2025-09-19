#include "Lighting.hlsli"
#include "Height.hlsli"

cbuffer MatrixBuffer : register(b0)
{
	matrix worldMatrix;
	matrix viewMatrix;
	matrix projectionMatrix;
	matrix rotationMatrix;
	matrix lightViewMatrix[MAX_LIGHTS][6];
	matrix lightProjMatrix[MAX_LIGHTS];
	int lightTypes[MAX_LIGHTS];
};

struct InputType
{
	float3 position : POSITION;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
};

struct OutputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float3 worldPosition : POSITION;
	float3 normal : NORMAL;
};

OutputType main(InputType input)
{
	OutputType output;
	
	// Calculate the position of the new vertex against the world, view, and projection matrices.
	output.position = mul(float4(input.position, 1.0f), worldMatrix);
	output.position = mul(output.position, viewMatrix);
	output.position = mul(output.position, projectionMatrix);
	
	output.worldPosition = mul(float4(input.position, 1.0f), worldMatrix);
    
    // Calculate the position of the vertice as viewed by the light source.
	for (int i = 0; i < MAX_LIGHTS; i++)
	{
		int maxViews = (lightTypes[i] == 0 ? 6 : 1);
		for (int j = 0; j < 6; j++)
		{
			// Fill non-point light views past 0 with garbage (we don't need these)
			if (j >= maxViews)
			{
				output.lightViewPos[i][j] = float4(0.0f, 1.0f, 2.0f, 3.0f);
			}
			else
			{
				output.lightViewPos[i][j] = mul(float4(input.position, 1.0f), worldMatrix);
				output.lightViewPos[i][j] = mul(output.lightViewPos[i][j], lightViewMatrix[i][j]);
				output.lightViewPos[i][j] = mul(output.lightViewPos[i][j], lightProjMatrix[i]);
			}
		}
	}
	
	// Rotate normals
	output.normal = mul(float4(input.normal, 1), rotationMatrix);
	output.tex = input.tex;

	return output;
}