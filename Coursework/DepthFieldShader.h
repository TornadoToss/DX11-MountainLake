// Motion blur shader handler
// Loads motion blur shaders (vs and ps)
// Passes screen width to shaders, for sample coordinate calculation
#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class DepthFieldShader : public BaseShader
{
private:
	struct BlurBufferType
	{
		float strength;
		int samples;
		XMFLOAT2 pad;
	};
	struct CamBufferType
	{
		XMFLOAT3 camPos;
		int pad = 494;
	};

public:

	DepthFieldShader(ID3D11Device* device, HWND hwnd);
	~DepthFieldShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* focusTexture, ID3D11ShaderResourceView* blurTexture, ID3D11ShaderResourceView* dilateTexture, ID3D11ShaderResourceView* depthMap, XMFLOAT3 campos);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11Buffer* blurBuffer;
};