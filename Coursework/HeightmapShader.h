// Light shader.h
// Basic single light shader setup
#pragma once

#include "DXF.h"
#include "StructHelper.h"

using namespace std;
using namespace DirectX;

class HeightmapShader : public BaseShader
{

public:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		XMMATRIX lightView[MAX_LIGHTS][6];
		XMMATRIX lightProjection[MAX_LIGHTS];
	};
	struct TessBufferType {
		XMFLOAT4 tEdgeFactors;
		XMFLOAT2 tCamDistances;
		XMINT2 pad;
		XMFLOAT3 camPos;
		bool dynamicTess, padB0, padB1, padB2;
	};
	struct LightTypeNumBufType {
		int lightTypes[MAX_LIGHTS];
		XMFLOAT3 camPos;
		int pad;
	};

	HeightmapShader(ID3D11Device* device, HWND hwnd);
	~HeightmapShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, bool dynamicTess, XMFLOAT4 tFactorsEdge, XMFLOAT2 tFactorsIn, XMFLOAT3 camPos, ID3D11ShaderResourceView* heightTex, ID3D11ShaderResourceView* (&depthMaps)[MAX_LIGHTS][6], Light** light, int numLights, bool doShadow);

private:
	void initShader(const wchar_t* vsFilename, const wchar_t* psFilename);
	void initShader(const wchar_t* vsFilename, const wchar_t* hsFilename, const wchar_t* dsFilename, const wchar_t* psFilename);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* tessBuffer;
	ID3D11Buffer* lightBuffer;
	ID3D11Buffer* lightTypeNumBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11SamplerState* sampleStateShadow;
};
