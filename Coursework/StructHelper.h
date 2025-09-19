#pragma once
#include "DXF.h"

// Define max values
constexpr int MAX_LIGHTS{ 4 };
constexpr int MAX_WAVES{ 8 };

// The directions used to generate view matrices for point lights
constexpr XMFLOAT3 POINT_LIGHT_DIRS[6] = { XMFLOAT3(1.0f, 0.0f, 0.0f), 
									XMFLOAT3(-1.0f, 0.0f, 0.0f), 
									XMFLOAT3(0.0f, 1.0f, 0.0f), 
									XMFLOAT3(0.0f, -1.0f, 0.0f), 
									XMFLOAT3(0.0f, 0.0f, 1.0f), 
									XMFLOAT3(0.0f, 0.0f, -1.0f), };

// General struct containing all lighting information
struct LightStruct {
	XMFLOAT4 diffuse = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	XMFLOAT4 ambient = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	XMFLOAT4 specular = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	XMFLOAT3 direction = XMFLOAT3(0.0f, 0.01f, 0.0f);
	int type = 0; //0 = point, 1 = directional, 2 = spot
	XMFLOAT3 position = XMFLOAT3(0.0f, 0.0f, 0.0f);
	float range = 100.0f;
	XMFLOAT3 attenuation = XMFLOAT3(0.2f, 0.05f, 0.0f);
	float cone = 30.0f;
};

// General struct of light buffer
struct LightBufferType
{
	LightStruct l[MAX_LIGHTS];
	int numLights;
	bool shadowToggle = true;
	XMINT2 pad = XMINT2(0,0);
};

// Struct containing wave information
struct Wave {
	float steep = 0;
	float wavelength = 1;
	XMFLOAT2 direction = XMFLOAT2(1,0);
};