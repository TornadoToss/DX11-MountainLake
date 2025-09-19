// Tessellation pixel shader
// Output colour passed to stage.

#include "Lighting.hlsli"
#include "Depth.hlsli"

Texture2D texture0 : register(t0);
Texture2D depthMapTexture[MAX_LIGHTS][6] : register(t1);
SamplerState sampler0 : register(s0);
SamplerState shadowSampler : register(s1);

static const float waterSpec = 50.0f;

cbuffer LightBuffer : register(b0)
{
	LightStruct l[MAX_LIGHTS];
	int numlights;
	float3 camPos;
	bool shadowToggle;
	int depthPosToggle;
	int2 pad;
};

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float4 worldPosition : POSITION;
	float3 normal : NORMAL;
};

float4 main(InputType input) : SV_TARGET
{
	//return float4(input.normal, 1);
	//return texture0.Sample(sampler0, input.tex);
	if (depthPosToggle == 1) return getDepthValue(input.position);
	if (depthPosToggle == 2) return input.worldPosition;
	
	float shadowMapBias = 0.0025f;
	float4 colour = float4(0.f, 0.f, 0.f, 1.f);
	float4 textureColour = texture0.Sample(sampler0, input.tex);
    
	// Ignore lighting calculations if there are no lights
	if (numlights == 0) return textureColour;
	
	// Iterate through lights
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
					colour += calculateLighting(l[i], input.worldPosition, input.normal, camPos, waterSpec);
					break;
				}
			}
		}
		colour += l[i].ambient;
	}
	
	return saturate(colour) * textureColour;
}