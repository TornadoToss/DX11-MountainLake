// Works with any position float4 so long as wvp mul is done
float4 getDepthValue(float4 position) : SV_TARGET
{	
	// Get the depth value of the pixel by dividing the Z pixel depth by the homogeneous W coordinate.
	float depthValue = position.z / position.w;
	return float4(depthValue, depthValue, depthValue, 1.0f);
}

//From https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping
float linearizeDepth(float depth)
{
	// Hardcode near and far plane values, since I do not intend to change them
	const float nearPlane = 0.1f;
	const float farPlane = 200.0f;
	
	float z = depth * 2.0f - 1.0f;
	return (2 * nearPlane * farPlane) / (farPlane + nearPlane - z * (farPlane - nearPlane));
}