#pragma once

#include "BaseShader.h"
#include "Light.h"
#include "StructHelper.h"

using namespace std;
using namespace DirectX;

class BillboardShader : public BaseShader
{
private:
	struct CameraBufferType {
		XMFLOAT3 camPos;
		float pad;
	};
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		XMMATRIX lightView[MAX_LIGHTS][6];
		XMMATRIX lightProjection[MAX_LIGHTS];
		int lightTypes[MAX_LIGHTS];
	};
public:
	BillboardShader(ID3D11Device* device, HWND hwnd);
	~BillboardShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* texture, ID3D11ShaderResourceView* heightTex, ID3D11ShaderResourceView* scaleTex, XMFLOAT3 camPos, ID3D11ShaderResourceView* (&depthMaps)[MAX_LIGHTS][6], Light** light, int numLights);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);
	void initShader(const wchar_t* vs, const wchar_t* ps, const wchar_t* gs);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* cameraBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11SamplerState* sampleStateShadow;
};

