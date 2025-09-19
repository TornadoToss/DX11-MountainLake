// Billboard geometry shader
// Where the billboarding happens
#include "Lighting.hlsli"

cbuffer MatrixBuffer : register(b0)
{
	matrix worldMatrix;
	matrix viewMatrix;
	matrix projectionMatrix;
	matrix lightViewMatrix[MAX_LIGHTS][6];
	matrix lightProjMatrix[MAX_LIGHTS];
	int lightTypes[MAX_LIGHTS];
};

cbuffer CameraBuffer : register(b1)
{
	float3 camPos;
	float pad;
}

struct InputType
{
	float3 position : POSITION;
	float3 lightNorm : NORMAL;
	float scale : TEXCOORD0;
};

struct GSOutput
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float4 lightViewPos[MAX_LIGHTS][6] : TEXCOORD1;
	float3 normal : NORMAL;
	float4 worldPosition : POSITION;
};

[maxvertexcount(4)]
void main( point InputType input[1], inout TriangleStream< GSOutput > output )
{
	// Discard rendering grass if it's too far in the lake or on too steep a hill
	if (input[0].position.y < 7.25f) return;
	if (input[0].lightNorm.y < 0.4f) return;
	
	// Get world position using world matrix
	float3 worldPos = mul(float4(input[0].position, 1.0f), worldMatrix);
	
	// Calculate the facing direction of the quad 
	float3 faceDir = worldPos - camPos;
	faceDir.y = 0.0f; // should never be facing up or down
	faceDir = normalize(-faceDir);
	
	// Calculate right vector as a cross product of the facing direction and up vector
	float3 up = { 0.0f, 1.0f, 0.0f };
	float3 right = normalize(cross(faceDir, up));
	
	// Scale up and right vectors to create fluctuating sizes of grass
	up *= input[0].scale;
	right *= input[0].scale;
	
	// Fill out vertex positions using the right and up vectors
	float3 verts[4];
	verts[0] = input[0].position - right; 
	verts[1] = input[0].position + right; 
	verts[2] = input[0].position - right + up;
	verts[3] = input[0].position + right + up; 

    // Fill out vertex texture coordinates 
	float2 texCoord[4];
	texCoord[0] = float2(0, 1);
	texCoord[1] = float2(1, 1);
	texCoord[2] = float2(0, 0);
	texCoord[3] = float2(1, 0);
	
	// Finally, construct the quad using the vertex data, and send data to PS
	GSOutput element;
	for (uint i = 0; i < 4; i++)
	{
		element.worldPosition = mul(float4(verts[i], 1.0f), worldMatrix);
		element.position = mul(element.worldPosition, viewMatrix);
		element.position = mul(element.position, projectionMatrix);
		
		element.tex = texCoord[i];
		
		// normal for lighting is mapped to to terrain normal to create more realistic lighting,
		// as opposed to facing direction, otherwise lighting would change as camera moves
		element.normal = normalize(input[0].lightNorm); 
		
		 // Calculate the position of the vertice as viewed by the light source.
		for (int p = 0; p < MAX_LIGHTS; p++)
		{
			int maxViews = (lightTypes[p] == 0 ? 6 : 1);
			for (int q = 0; q < 6; q++)
			{
				// Fill non-point light views past 0 with garbage (we don't need these)
				if (q >= maxViews)
				{
					element.lightViewPos[p][q] = float4(0.0f, 1.0f, 2.0f, 3.0f);
				}
				else
				{
					element.lightViewPos[p][q] = mul(float4(verts[i], 1.0f), worldMatrix);
					element.lightViewPos[p][q] = mul(element.lightViewPos[p][q], lightViewMatrix[p][q]);
					element.lightViewPos[p][q] = mul(element.lightViewPos[p][q], lightProjMatrix[p]);
				}
			}
		}
		
		output.Append(element);
	}
}