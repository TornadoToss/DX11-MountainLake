#pragma once

#include "DXF.h"
#include "StructHelper.h"

using namespace std;
using namespace DirectX;

class PBRShader : public BaseShader
{
private:
	struct LightStruct {
		XMFLOAT4 diffuse = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
		XMFLOAT3 direction = XMFLOAT3(0.0f, 0.0f, 0.0f);
		int pad = 0;
		XMFLOAT3 position = XMFLOAT3(0.0f, 0.0f, 0.0f);
		int pad1 = 1;
	};
	struct LightBufferType
	{
		LightStruct l[MAX_LIGHTS];
		XMFLOAT3 albedo;
		int numLights;
		XMFLOAT3 camPos;
		float metallic;
		float roughness;
		float ao;
		XMFLOAT2 pad = XMFLOAT2(0.3f, 0.2f);
	};

public:
	PBRShader(ID3D11Device* device, HWND hwnd);
	~PBRShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* texture, Light** light, int numLights, XMFLOAT3 campos, float metal, float rough, float scale);

private:
	void initShader(const wchar_t* cs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11Buffer* lightBuffer;
};

