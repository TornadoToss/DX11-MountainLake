#include "Lighting.hlsli"

Texture2D texture0 : register(t0);
Texture2D depthMapTexture[MAX_LIGHTS][6] : register(t1);
SamplerState sampler0 : register(s0);
SamplerState shadowSampler : register(s1);

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float3 normal : NORMAL;
	float4 worldPosition : POSITION;
};

cbuffer LightBuffer : register(b0)
{
	LightStruct l[MAX_LIGHTS];
	int numlights;
	bool shadowToggle;
	int2 pad;
};

float4 main(InputType input) : SV_TARGET
{
	// Get texture colour and discard pixels with high enough alpha,
	// which would render as black otherwise
	float4 textureColour = texture0.Sample(sampler0, input.tex);
	clip(textureColour.a < 0.4 ? -1 : 1);
	
	float shadowMapBias = 0.005f;
	float4 colour = float4(0.f, 0.f, 0.f, 1.f);
    
	// Ignore lighting calculations if there are no lights
	if (numlights == 0) return textureColour;
	
	for (int i = 0; i < numlights; i++)
	{
		int maxViews = (l[i].type == 0 ? 6 : 1);
		
		// Iterate through shadows
		for (int j = 0; j < maxViews; j++)
		{
			float2 pTexCoord = getProjectiveCoords(input.lightViewPos[i][j]);
			if (hasDepthData(pTexCoord) || shadowToggle == false)
			{
				if (!isInShadow(depthMapTexture[i][j], shadowSampler, pTexCoord, input.lightViewPos[i][j], shadowMapBias) || shadowToggle == false)
				{
					colour += calculateLighting(l[i], input.worldPosition, input.normal);
					break;
				}
			}
		}
		colour += l[i].ambient;
	}
	return saturate(colour) * textureColour;
	return colour;
}