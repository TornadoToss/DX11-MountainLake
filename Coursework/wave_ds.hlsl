// Tessellation domain shader
// After tessellation the domain shader processes the all the vertices
#include "Waves.hlsli"
#include "Lighting.hlsli"

Texture2D texture0 : register(t0);
SamplerState sampler0 : register(s0);

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
	matrix lightViewMatrix[MAX_LIGHTS][6];
	matrix lightProjMatrix[MAX_LIGHTS];
	int lightTypes[MAX_LIGHTS];
};

cbuffer WaveBuffer : register(b1)
{
	Wave waves[8];
	int numWaves;
	float time;
	int2 pad;
};

struct ConstantOutputType
{
    float edges[4] : SV_TessFactor;
    float inside[2] : SV_InsideTessFactor;
};

struct InputType
{
    float4 position : POSITION;
	float2 tex : TEXCOORD0;
};

struct OutputType
{
    float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float4 worldPosition : POSITION;
	float3 normal : NORMAL;
};

[domain("quad")]
OutputType main(ConstantOutputType input, float2 uvwCoord : SV_DomainLocation, const OutputPatch<InputType, 4> patch)
{
    float3 vPos1, vPos2, vertexPosition;
    OutputType output;
 
    // Determine the position of the new vertex using uv coords from tessellator.
    vPos1 = lerp(patch[0].position, patch[1].position, uvwCoord.y);
    vPos2 = lerp(patch[3].position, patch[2].position, uvwCoord.y);
    vertexPosition = lerp(vPos1, vPos2, uvwCoord.x);
		    
	// Same as above with vertex uv coords.
	float2 v1tex = lerp(patch[0].tex, patch[1].tex, uvwCoord.y);
	float2 v2tex = lerp(patch[3].tex, patch[2].tex, uvwCoord.y);
	float2 vertexTex = lerp(v1tex, v2tex, uvwCoord.x);
	output.tex = vertexTex;
    
	// Declare the tangent and binormal for a flat plane with normal (0, 1, 0)
	float3 tangent = float3(1, 0, 0);
	float3 binormal = float3(0, 0, 1);
	
	// Loop through each wave and displace the vertex, updating the tangent and binormal with each wave
	for (int i = 0; i < numWaves; i++)
	{
		vertexPosition += CalcWave(vertexPosition, waves[i], time, binormal, tangent);
	}
	
	// Calculate the normal as a cross product of binorm and tangent
	output.normal = normalize(cross(binormal, tangent));
	
    // Calculate the position of the new vertex against the world, view, and projection matrices.
	output.position = mul(float4(vertexPosition, 1.0f), worldMatrix);
	output.position = mul(output.position, viewMatrix);
    output.position = mul(output.position, projectionMatrix);
	
	output.worldPosition = mul(float4(vertexPosition, 1.0f), worldMatrix);
    
    // Calculate the position of the vertice as viewed by the light source.
	for (int i = 0; i < MAX_LIGHTS; i++)
	{
		int maxViews = (lightTypes[i] == 0 ? 6 : 1);
		for (int j = 0; j < 6; j++)
		{
			// Fill non point light views past 0 with garbage (we don't need them)
			if (j >= maxViews)
			{
				output.lightViewPos[i][j] = float4(0.0f, 1.0f, 2.0f, 3.0f);
			}
			else
			{
				output.lightViewPos[i][j] = mul(float4(vertexPosition, 1.0f), worldMatrix);
				output.lightViewPos[i][j] = mul(output.lightViewPos[i][j], lightViewMatrix[i][j]);
				output.lightViewPos[i][j] = mul(output.lightViewPos[i][j], lightProjMatrix[i]);
			}
		}
	}

    return output;
}

