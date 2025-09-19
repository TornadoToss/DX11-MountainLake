// Samples a heightmap and returns the value of how much to displace the vertex in object space
float GetHeight(float2 uv, Texture2D heightmap, SamplerState hSampler)
{
	return heightmap.SampleLevel(hSampler, uv, 0).r * 30;
}

// Partial differentiation to get the normal from a heightmap texture at any UV
float3 CalcNormal(float2 uv, Texture2D heightmap, SamplerState hSampler)
{
	// Store image dimensions
	int2 imgDimensions;
	heightmap.GetDimensions(imgDimensions.x, imgDimensions.y);
	
	float tbias = 4.0f; // Gap between sampled pixels, in pixels
	
	// Calculate the offset in sampled pixels in uv coordinates
	float2 uvOff;
	uvOff.x = tbias / imgDimensions.x;
	uvOff.y = tbias / imgDimensions.y;
	
	// Calculate the offset in world space (the 100 value is because the terrain is 100x100 units in world space)
	float2 worldOff = uvOff * 100;
	
	// The "numerator" in the following variables refers to the numerator of the central diffrence approximation,
	// (f(x+h) - f(x-h)) / 2h
	
	// Get the height difference in the X axis (U texcoord) - dy/dx
	float uNumerator = GetHeight(float2(uv.x + uvOff.x, uv.y), heightmap, hSampler) - GetHeight(float2(uv.x - uvOff.x, uv.y), heightmap, hSampler);
	
	// Get the height difference on the Z axis (V texcoord) - dy/dz
	float vNumerator = GetHeight(float2(uv.x, uv.y + uvOff.y), heightmap, hSampler) - GetHeight(float2(uv.x, uv.y - uvOff.y), heightmap, hSampler);
	
	// Load these height differences into a vector
	// worldOff is * 2 to complete the / 2h step of central difference approx.
	float3 uDiff = float3(2 * worldOff.x, uNumerator, 0);
	float3 vDiff = float3(0, vNumerator, 2 * worldOff.y);
	
	// Calculate cross product of tangents to find normal
	return normalize(-cross(uDiff, vDiff));
}