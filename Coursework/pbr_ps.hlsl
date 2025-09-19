// PBR (physically based rendering) pixel shader
// Standard lighting shader, calculates lighting with multiple lights and textures based on an approximation of real world physical properties
// https://learnopengl.com/PBR/Lighting
#include "Lighting.hlsli"

static const float PI = 3.14159265f;

Texture2D texture0 : register(t0);
SamplerState sampler0 : register(s0);

struct PBRLightStruct
{
	float4 diffuse;
	float3 direction;
	int pad;
	float3 position;
	int pad1;
};

cbuffer LightBuffer : register(b0)
{
	PBRLightStruct l[MAX_LIGHTS];
	float3 albedo;
	int numlights;
	float3 camPos;
	float metallic;
	float roughness;
	float ao;
	float2 pad;
};

struct InputType
{
	float4 position : SV_POSITION;
	float4 worldPosition : POSITIONT;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
};

float DistributionGGX(float3 n, float3 hway, float rough)
{
	float a = rough * rough;
	float a2 = a * a;
	float NdotH = max(dot(n, hway), 0.0);
	float NdotH2 = NdotH * NdotH;
	
	float denom = (NdotH2 * (a2 - 1.0) + 1.0);
	denom = PI * denom * denom;
	
	return a2 / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
	float r = (roughness + 1.0);
	float k = (r * r) / 8.0;

	float num = NdotV;
	float denom = NdotV * (1.0 - k) + k;
	
	return num / denom;
}

float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
	float NdotV = max(dot(N, V), 0.0);
	float NdotL = max(dot(N, L), 0.0);
	float ggx2 = GeometrySchlickGGX(NdotV, roughness);
	float ggx1 = GeometrySchlickGGX(NdotL, roughness);
	
	return ggx1 * ggx2;
}

float3 fresnelSchlick(float cosTheta, float3 F0)
{
	return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float4 main(InputType input) : SV_TARGET
{
	float3 wPos = input.worldPosition.xyz;
	float3 normal = normalize(input.normal);
	float3 camToPixel = normalize(camPos - wPos);

	float3 F0 = float3(0.04f, 0.04f, 0.04f);
	float3 texColour = texture0.Sample(sampler0, input.tex);
	F0 = lerp(F0, texColour, metallic);
	           
    // reflectance equation
	float3 Lo = float3(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < numlights; ++i)
	{
        // calculate per-light radiance
		float3 L = normalize(l[i].position - wPos);
		float3 H = normalize(camToPixel + L);
		float distance = length(l[i].position - wPos);
		float attenuation = 1.0 / (distance * distance);
		float3 radiance = l[i].diffuse.xyz * attenuation;
        
        // cook-torrance brdf
		// NDF = normal distribution function, G = geometry function, F = fresnel equation
		float NDF = DistributionGGX(normal, H, roughness);
		float G = GeometrySmith(normal, camToPixel, L, roughness);
		float3 F = fresnelSchlick(max(dot(H, camToPixel), 0.0), F0);
        
		// kS = reflected light, kD = refracted light
		float3 kS = F;
		float3 kD = float3(1.0f, 1.0f, 1.0f) - kS;
		kD *= 1.0 - metallic;
        
		float3 numerator = NDF * G * F;
		float denominator = 4.0 * max(dot(normal, camToPixel), 0.0) * max(dot(normal, L), 0.0);
		float3 specular = numerator / max(denominator, 0.0001); // max to prevent divide by 0
            
        // add to outgoing radiance Lo
		float NdotL = max(dot(normal, L), 0.0);
		Lo += (kD * texColour / PI + specular) * radiance * NdotL;
	}
  
	float3 ambient = float3(0.03f, 0.03f, 0.03f) * texColour * ao;
	float3 color = ambient + Lo;
	
	color = color / (color + float3(1.0f, 1.0f, 1.0f));
	color = pow(color, float3((1.0f / 2.2f), (1.0f / 2.2f), (1.0f / 2.2f)));
   
	return float4(color.xyz, 1.0f);
}