// Light shader.h
// Basic single light shader setup
#pragma once

#include "DXF.h"
#include "StructHelper.h"

using namespace std;
using namespace DirectX;

class WaveShader : public BaseShader
{

public:
	struct MatrixBufferType 
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		XMMATRIX lightView[MAX_LIGHTS][6];
		XMMATRIX lightProjection[MAX_LIGHTS];
		int lightTypes[MAX_LIGHTS];
	};
	struct TessBufferType {
		XMFLOAT2 tCamDistances;
		XMINT2 pad;
		XMFLOAT3 camPos;
		int pad1;
	};
	struct WaveBufferType {
		Wave waves[8];
		int numWaves;
		float time;
		XMINT2 pad = XMINT2(0, 0);
	};

	// padB[n] variables are to effectively make each bool 4 bytes, as they are 4 bytes in HLSL.
	struct LightBufferType
	{
		LightStruct l[MAX_LIGHTS];
		int numLights;
		XMFLOAT3 camPos;
		bool shadowToggle, padB0, padB1, padB2;
		int depthPosToggle;
		XMINT2 pad;
	};

	WaveShader(ID3D11Device* device, HWND hwnd);
	~WaveShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, XMFLOAT2 tFactorsIn, XMFLOAT3 camPos, ID3D11ShaderResourceView* texture, ID3D11ShaderResourceView* depthMaps[][6], Light** light, int numLights, bool doShadow, int depthPos, Wave* waves, int numWaves, float time);

private:
	void initShader(const wchar_t* vsFilename, const wchar_t* psFilename);
	void initShader(const wchar_t* vsFilename, const wchar_t* hsFilename, const wchar_t* dsFilename, const wchar_t* psFilename);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* tessBuffer;
	ID3D11Buffer* lightBuffer;
	ID3D11Buffer* waveBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11SamplerState* sampleStateShadow;
};
