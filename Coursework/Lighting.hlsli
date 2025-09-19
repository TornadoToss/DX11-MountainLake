// HLSLI for structs and lighting functions related to light
// Frank Luna book :pray:

// max number of lights
const static int MAX_LIGHTS = 4;

struct LightStruct
{
	float4 diffuse;
	float4 ambient;
	float4 specular;
	float3 direction;
	int type; //0 = point, 1 = directional, 2 = spot
	float3 position;
	float range;
	float3 attenuation;
	float cone; // for spotlight only
};

bool isInShadow(Texture2D sMap, SamplerState sample, float2 uv, float4 lightViewPosition, float bias)
{
    // Sample the shadow map (get depth of geometry)
	float depthValue = sMap.Sample(sample, uv).r;
	// Calculate the depth from the light.
	float lightDepthValue = lightViewPosition.z / lightViewPosition.w;
	lightDepthValue -= bias;

	// Compare the depth of the shadow map value and the depth of the light to determine whether to shadow or to light this pixel.
	if (lightDepthValue < depthValue)
	{
		return false;
	}
	return true;
}

float2 getProjectiveCoords(float4 lightViewPosition)
{
    // Calculate the projected texture coordinates.
	float2 projTex = lightViewPosition.xy / lightViewPosition.w;
	projTex *= float2(0.5, -0.5);
	projTex += float2(0.5f, 0.5f);
	return projTex;
}

// Is the gemoetry in our shadow map
bool hasDepthData(float2 uv)
{
	if (uv.x < 0.f || uv.x > 1.f || uv.y < 0.f || uv.y > 1.f)
	{
		return false;
	}
	return true;
}

float4 calculatePointLight(LightStruct light, float3 worldPosition, float3 normal)
{
	float4 ambientOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	
	float3 lightVec = light.position - worldPosition;
	float distance = length(lightVec);
	if (distance > light.range)
		return float4(0.0f, 0.0f, 0.0f, 0.0f);
    
	lightVec = normalize(lightVec);
    
	float diffuseFactor = saturate(dot(lightVec, normal));
	if (diffuseFactor > 0.0f)
	{
        //float3 v = reflect(-lightVec, input.normal);
        //float specFactor = pow(max(dot()))
        
		diffuseOut = saturate(diffuseFactor * light.diffuse);
		ambientOut = light.ambient;
	}
	
	float att = saturate(1.0f / dot(light.attenuation, float3(1.0f, distance, distance * distance)));
	diffuseOut = saturate(diffuseOut * att);
	return diffuseOut;
}

float4 calculateDirectionalLight(LightStruct light, float3 normal)
{
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	
	float3 lightVec = -light.direction;
	float diffuseFactor = dot(lightVec, normal);
	if (diffuseFactor > 0.0f)
	{
		diffuseOut = diffuseFactor * light.diffuse;
	}
	return diffuseOut;
}

float4 calculateSpotlight(LightStruct light, float3 worldPosition, float3 normal)
{
	float4 ambientOut = { 0.0f, 0.0f, 0.0f, 0.0f };
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 0.0f };
	//float4 specularColourF = { 0.0f, 0.0f, 0.0f, 0.0f };
    
	float3 lightVec = light.position - worldPosition;
	float distance = length(lightVec);
	if (distance > light.range) return float4(0.0f, 0.0f, 0.0f, 0.0f);
    
	lightVec = normalize(lightVec);
    
	float diffuseFactor = dot(lightVec, normal);
	if (diffuseFactor > 0.0f)
	{
        //float3 v = reflect(-lightVec, input.normal);
        //float specFactor = pow(max(dot()))
        
		diffuseOut = diffuseFactor * light.diffuse;
		ambientOut = light.ambient;
	}
	float spot = saturate(pow(max(dot(-lightVec, light.direction), 0.0f), light.cone));
	float att = spot / dot(light.attenuation, float3(1.0f, distance, distance * distance));
	ambientOut *= spot;
	diffuseOut *= att;
	return diffuseOut;
}

float4 calculateLighting(LightStruct light, float3 worldPosition, float3 normal)
{
	switch (light.type)
	{
		case 0:
			return calculatePointLight(light, worldPosition, normal);
		case 1:
			return calculateDirectionalLight(light, normal);
		case 2:
			return calculateSpotlight(light, worldPosition, normal);
		default:
			return float4(0.0f, 0.0f, 0.0f, 0.0f);
	}
}

float4 calculatePointLight(LightStruct light, float3 worldPosition, float3 normal, float3 camPos, float specPower)
{
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	float4 specularOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	
	float3 lightVec = light.position - worldPosition;
	float distance = length(lightVec);
	if (distance > light.range)
		return float4(0.0f, 0.0f, 0.0f, 0.0f);
    
	lightVec = normalize(lightVec);
    
	float diffuseFactor = saturate(dot(lightVec, normal));
	if (diffuseFactor > 0.0f)
	{
        float3 v = reflect(-lightVec, normal);
		float3 toEye = normalize(camPos - worldPosition);
		float specFactor = pow(max(dot(v, toEye), 0.0f), specPower);
        
		diffuseOut = saturate(diffuseFactor * light.diffuse);
		specularOut = specFactor * light.specular;
	}
	
	float att = saturate(1.0f / dot(light.attenuation, float3(1.0f, distance, distance * distance)));
	diffuseOut = saturate(diffuseOut * att);
	specularOut = (specularOut * att);
	return diffuseOut + specularOut;
}

float4 calculateDirectionalLight(LightStruct light, float3 worldPosition, float3 normal, float3 camPos, float specPower)
{
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	float4 specularOut = { 0.0f, 0.0f, 0.0f, 1.0f };
	
	float3 lightVec = -light.direction;
	float diffuseFactor = dot(lightVec, normal);
	if (diffuseFactor > 0.0f)
	{
		float3 v = reflect(-lightVec, normal);
		float3 toEye = normalize(camPos - worldPosition);
		float specFactor = pow(max(dot(v, toEye), 0.0f), specPower);
		
		diffuseOut = diffuseFactor * light.diffuse;
		if (length(float3(light.specular.xyz)) > 0.001)
			specularOut = specFactor * light.specular;
	}
	return diffuseOut + specularOut;
}

float4 calculateSpotlight(LightStruct light, float3 worldPosition, float3 normal, float3 camPos, float specPower)
{
	float4 diffuseOut = { 0.0f, 0.0f, 0.0f, 0.0f };
	float4 specularOut = { 0.0f, 0.0f, 0.0f, 1.0f };
    
	float3 lightVec = light.position - worldPosition;
	float distance = length(lightVec);
	if (distance > light.range)
		return float4(0.0f, 0.0f, 0.0f, 0.0f);
    
	lightVec = normalize(lightVec);
    
	float diffuseFactor = dot(lightVec, normal);
	if (diffuseFactor > 0.0f)
	{
		float3 v = reflect(-lightVec, normal);
		float3 toEye = normalize(camPos - worldPosition);
		float specFactor = pow(max(dot(v, toEye), 0.0f), specPower);
        
		diffuseOut = diffuseFactor * light.diffuse;
		specularOut = specFactor * light.specular;
	}
	float spot = saturate(pow(max(dot(-lightVec, light.direction), 0.0f), light.cone));
	float att = spot / dot(light.attenuation, float3(1.0f, distance, distance * distance));
	specularOut *= att;
	diffuseOut *= att;
	return diffuseOut + specularOut;
}

// specular
float4 calculateLighting(LightStruct light, float3 worldPosition, float3 normal, float3 camPos, float specPower)
{
	switch (light.type)
	{
		case 0:
			return calculatePointLight(light, worldPosition, normal, camPos, specPower);
		case 1:
			return calculateDirectionalLight(light, worldPosition, normal, camPos, specPower);
		case 2:
			return calculateSpotlight(light, worldPosition, normal, camPos, specPower);
		default:
			return float4(0.0f, 0.0f, 0.0f, 0.0f);
	}
}