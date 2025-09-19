// motion blur shader
#include "DepthFieldShader.h"


DepthFieldShader::DepthFieldShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	// reusing horizontalBlur vs as there are no changes necessary
	initShader(L"texture_vs.cso", L"depthoffield_ps.cso");
}


DepthFieldShader::~DepthFieldShader()
{
	if (sampleState)
	{
		sampleState->Release();
		sampleState = 0;
	}
	if (matrixBuffer)
	{
		matrixBuffer->Release();
		matrixBuffer = 0;
	}
	if (layout)
	{
		layout->Release();
		layout = 0;
	}
	if (blurBuffer)
	{
		blurBuffer->Release();
		blurBuffer = 0;
	}

	//Release base shader components
	BaseShader::~BaseShader();
}


void DepthFieldShader::initShader(const wchar_t* vsFilename, const wchar_t* psFilename)
{
	D3D11_BUFFER_DESC matrixBufferDesc;
	D3D11_SAMPLER_DESC samplerDesc;
	D3D11_BUFFER_DESC blurBufferDesc;

	// Load (+ compile) shader files
	loadVertexShader(vsFilename);
	loadPixelShader(psFilename);

	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader.
	matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
	matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrixBufferDesc.MiscFlags = 0;
	matrixBufferDesc.StructureByteStride = 0;
	renderer->CreateBuffer(&matrixBufferDesc, NULL, &matrixBuffer);

	// Create a texture sampler state description.
	// Clamp to prevent sampling "sky" texture
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
	renderer->CreateSamplerState(&samplerDesc, &sampleState);

	// Setup the description of the screen size.
	blurBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	blurBufferDesc.ByteWidth = sizeof(BlurBufferType);
	blurBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	blurBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	blurBufferDesc.MiscFlags = 0;
	blurBufferDesc.StructureByteStride = 0;
	renderer->CreateBuffer(&blurBufferDesc, NULL, &blurBuffer);
}


void DepthFieldShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix, ID3D11ShaderResourceView* focusTexture, ID3D11ShaderResourceView* blurTexture, ID3D11ShaderResourceView* dilateTexture, ID3D11ShaderResourceView* depthMap, XMFLOAT3 campos)
{
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	MatrixBufferType* dataPtr;
	XMMATRIX tworld, tview, tproj;

	// Transpose the matrices to prepare them for the shader.
	tworld = XMMatrixTranspose(worldMatrix);
	tview = XMMatrixTranspose(viewMatrix);
	tproj = XMMatrixTranspose(projectionMatrix);

	deviceContext->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	dataPtr = (MatrixBufferType*)mappedResource.pData;
	dataPtr->world = tworld;// worldMatrix;
	dataPtr->view = tview;
	dataPtr->projection = tproj;
	deviceContext->Unmap(matrixBuffer, 0);
	deviceContext->VSSetConstantBuffers(0, 1, &matrixBuffer);

	CamBufferType* camPtr;
	deviceContext->Map(blurBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	camPtr = (CamBufferType*)mappedResource.pData;
	camPtr->camPos = campos;
	deviceContext->Unmap(blurBuffer, 0);
	deviceContext->PSSetConstantBuffers(0, 1, &blurBuffer);

	// Set shader texture resource in the pixel shader.
	deviceContext->PSSetShaderResources(0, 1, &focusTexture);
	deviceContext->PSSetShaderResources(1, 1, &blurTexture);
	deviceContext->PSSetShaderResources(2, 1, &dilateTexture);
	deviceContext->PSSetShaderResources(3, 1, &depthMap);
	deviceContext->PSSetSamplers(0, 1, &sampleState);
}



