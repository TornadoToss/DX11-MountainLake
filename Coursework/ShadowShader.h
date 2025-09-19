// Light shader.h
// Basic single light shader setup
#pragma once

#include "DXF.h"
#include "StructHelper.h"

using namespace std;
using namespace DirectX;

class ShadowShader : public BaseShader
{

public:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		XMMATRIX rotation;
		XMMATRIX lightView[MAX_LIGHTS][6];
		XMMATRIX lightProjection[MAX_LIGHTS];
		int lightTypes[MAX_LIGHTS];
	};
	struct LightBufferType
	{
		LightStruct l[MAX_LIGHTS];
		int numLights;
		XMFLOAT3 camPos;
		bool shadowToggle, padB0, padB1, padB2;
		XMINT3 pad;
	};

	ShadowShader(ID3D11Device* device, HWND hwnd);
	~ShadowShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, const XMMATRIX& rotation, ID3D11ShaderResourceView* texture, XMFLOAT3 camPos, ID3D11ShaderResourceView* (&depthMaps)[MAX_LIGHTS][6], Light** light, int numLights, bool doShadow);

private:
	void initShader(const wchar_t* vsFilename, const wchar_t* psFilename);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* lightBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11SamplerState* sampleStateShadow;
};
