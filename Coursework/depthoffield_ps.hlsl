// Dilation pixel shader

#include "Lighting.hlsli"

// Texture and sampler registers
Texture2D focusTex : register(t0);
Texture2D blurTex : register(t1);
Texture2D dilateTex : register(t2);
Texture2D depthMap : register(t3);
SamplerState Sampler0 : register(s0);

struct InputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
};

cbuffer CamBuffer : register(b0)
{
	float3 camPos;
	int pad;
};

float4 main(InputType input) : SV_TARGET
{	
	// Get depth from the position texture
	float centerDepth = depthMap.Sample(Sampler0, float2(0.5f, 0.5f)).w;
	float depth = depthMap.Sample(Sampler0, input.tex).w;
	
	float minDistance = 5.0f;
	float maxDistance = 15.0f;
	
	// Determine how much to blur the current pixel using the minimum and maxmimum distances
	// and the difference in depth values from the screen center and current pixel
	float blur = smoothstep(minDistance, maxDistance, abs(depth - centerDepth));
	
	float4 focusColour = focusTex.Sample(Sampler0, input.tex);	
	// If blur is 0, the pixel is completely in focus
	if (blur == 0)
	{
		return focusColour;
	}
	
	// If the difference between the pixel depth and center depth is positive, the pixel
	// is too close to the camera, and the blur texture is used
	if ((depth - centerDepth) > 0)
	{
		float4 blurColour = blurTex.Sample(Sampler0, input.tex);
		float4 fakeB = float4(1.0f, 0.0f, 1.0f, 1.0f);
		return lerp(focusColour, blurColour, blur);
	}
	
	// Otherwise, it is too far, and the dilated texture is used
	float4 fakeD = float4(0.0f, 1.0f, 1.0f, 1.0f);
	float4 dilateColour = dilateTex.Sample(Sampler0, input.tex);
	return lerp(focusColour, dilateColour, blur);
}