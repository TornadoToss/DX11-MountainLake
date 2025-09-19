// Tessellation Hull Shader
// Prepares control points for tessellation
#include "Lighting.hlsli"
struct InputType
{
    float4 position : POSITION;
	float2 tex : TEXCOORD0;
};

struct ConstantOutputType
{
    float edges[4] : SV_TessFactor;
    float inside[2] : SV_InsideTessFactor;
	float2 tex : TEXCOORD0;
};

struct OutputType
{
    float4 position : POSITION;
	float2 tex : TEXCOORD0;
};

cbuffer TessBuffer : register(b0)
{
    float2 tCamDistances;
    int2 pad;
    float3 camPos;
    int pad1;
};

cbuffer MatrixBuffer : register(b1)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
	matrix lightViewMatrix[MAX_LIGHTS];
	matrix lightProjMatrix[MAX_LIGHTS];
	int lightTypes[MAX_LIGHTS];
};

float calcTess(float3 pos)
{
	// Frank Luna book pg. 418/419 (pdf)
	// Get world space position of input pos, and find the distance between it and the camera
	float3 worldPos = mul(float4(pos, 1.0f), worldMatrix).xyz;
	float d = distance(worldPos, camPos);

	// Determine a tess factor based on the calculated distance
	float d1 = tCamDistances.x;
	float d2 = tCamDistances.y;
	float tess = (16.0f * saturate((d2 - d) / (d2 - d1)));
	tess = max(tess, 1);
	return tess;
}

ConstantOutputType PatchConstantFunction(InputPatch<InputType, 4> inputPatch, uint patchId : SV_PrimitiveID)
{    
	ConstantOutputType output;

	// Dynamic tessellation
	if (true)
	{
		//https://gamedev.stackexchange.com/questions/133540/directx-tessellation-cracks
		
		// Calculate the (object) position of each edge's center, and the quad center
		// Cycle through each inputPatch backwards as the quad is made counterclockwise
		float3 e0, e1, e2, e3;
		e0 = 0.5f * (inputPatch[0].position + inputPatch[1].position);
		e1 = 0.5f * (inputPatch[3].position + inputPatch[0].position);
		e2 = 0.5f * (inputPatch[2].position + inputPatch[3].position);
		e3 = 0.5f * (inputPatch[1].position + inputPatch[2].position);
		float3 localCenter = 0.25f * (inputPatch[0].position + inputPatch[1].position + inputPatch[2].position + inputPatch[3].position);
		
		// Set the tessellation factors for each edge of the quad
		output.edges[0] = calcTess(e0);
		output.edges[1] = calcTess(e1);
		output.edges[2] = calcTess(e2);
		output.edges[3] = calcTess(e3);

		// Set the tessellation factors for the inside of the quad
		float insideTess = calcTess(localCenter);
		output.inside[0] = output.inside[1] = insideTess;
		
		return output;
	}
	
	// User controlled tessellation
	// Set the tessellation factors for each edge of the quad
	output.edges[0] = tCamDistances.x;
	output.edges[1] = tCamDistances.y;
	output.edges[2] = tCamDistances.x;
	output.edges[3] = tCamDistances.x;

	// Set the tessellation factors for the inside of the quad
	// Variable name is slightly misleading but this code does as intended
	output.inside[0] = tCamDistances.x;
	output.inside[1] = tCamDistances.y;
  
	return output;
}

[domain("quad")]
[partitioning("fractional_even")]
[outputtopology("triangle_ccw")]
[outputcontrolpoints(4)]
[patchconstantfunc("PatchConstantFunction")]
OutputType main(InputPatch<InputType, 4> patch, uint pointId : SV_OutputControlPointID, uint patchId : SV_PrimitiveID)
{
    OutputType output;

    output.position = patch[pointId].position;
	output.tex = patch[pointId].tex;

    return output;
}