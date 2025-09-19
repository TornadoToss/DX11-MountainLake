// Colour shader.h
// Simple shader example.
#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;


class PositionShader : public BaseShader
{
private:
	struct DepthInfoBufferType { // 15 bytes of padding for 1 boolean...
		bool doHeightmap = false;
		bool padB0 = false; bool padB1 = false; bool padB2 = false;
		XMINT3 pad = XMINT3(0, 0, 0);
	};
public:

	PositionShader(ID3D11Device* device, HWND hwnd);
	~PositionShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* heighttex = nullptr);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* depthInfoBuffer;
	ID3D11SamplerState* sampleState;
};
