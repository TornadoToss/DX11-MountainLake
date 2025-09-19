// Motion blur shader handler
// Loads motion blur shaders (vs and ps)
// Passes screen width to shaders, for sample coordinate calculation
#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class DilationShader : public BaseShader
{
private:
	struct BlurBufferType
	{
		float strength;
		int samples;
		XMFLOAT2 pad;
	};
	struct ScreenInfoBufferType
	{
		XMINT2 screenSize;
		int blurSize;
		float blurSep;
	};

public:

	DilationShader(ID3D11Device* device, HWND hwnd);
	~DilationShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* texture, float separate, int size, XMINT2 screensize);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11Buffer* blurBuffer;
};