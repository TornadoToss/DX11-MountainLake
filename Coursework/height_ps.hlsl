// Tessellation pixel shader
// Output colour passed to stage.

#include "Lighting.hlsli"
#include "Height.hlsli"

Texture2D texture0 : register(t0);
Texture2D depthMapTexture[MAX_LIGHTS][6] : register(t1);
SamplerState sampler0 : register(s0);
SamplerState shadowSampler : register(s1);

cbuffer LightBuffer : register(b0)
{
	LightStruct l[MAX_LIGHTS];
	int numlights;
	bool shadowToggle;
	int2 pad;
};

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float3 worldPosition : POSITION;
};

float4 main(InputType input) : SV_TARGET
{
	float3 normal = normalize(CalcNormal(input.tex, texture0, sampler0));
	//return float4(normal, 1.0f);
	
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
					// Break after adding lighting to prevent the same light source from possibly applying light several times
					// (not that this should be possible regardless)
					colour += calculateLighting(l[i], input.worldPosition, normal);
					break;
				}
			}
		}
		colour += l[i].ambient;
	}
	return saturate(colour) * textureColour;

}