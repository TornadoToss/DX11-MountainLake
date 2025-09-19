#include "BillboardShader.h"

BillboardShader::BillboardShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"billboard_vs.cso", L"billboard_ps.cso", L"billboard_gs.cso");
}

BillboardShader::~BillboardShader()
{
	// Release the sampler state.
	if (sampleState)
	{
		sampleState->Release();
		sampleState = 0;
	}

	// Release the matrix constant buffer.
	if (matrixBuffer)
	{
		matrixBuffer->Release();
		matrixBuffer = 0;
	}

	// Release the layout.
	if (layout)
	{
		layout->Release();
		layout = 0;
	}

	//Release base shader components
	BaseShader::~BaseShader();
}


void BillboardShader::initShader(const wchar_t* vsFilename, const wchar_t* psFilename)
{
	D3D11_BUFFER_DESC matrixBufferDesc;
	D3D11_SAMPLER_DESC samplerDesc;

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

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&matrixBufferDesc, NULL, &matrixBuffer);
	matrixBufferDesc.ByteWidth = sizeof(CameraBufferType);
	renderer->CreateBuffer(&matrixBufferDesc, NULL, &cameraBuffer);

	// Create a texture sampler state description.
	samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	// Create the texture sampler state.
	renderer->CreateSamplerState(&samplerDesc, &sampleState);

	// Sampler for shadow map sampling.
	samplerDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.BorderColor[0] = 1.0f;
	samplerDesc.BorderColor[1] = 1.0f;
	samplerDesc.BorderColor[2] = 1.0f;
	samplerDesc.BorderColor[3] = 1.0f;
	renderer->CreateSamplerState(&samplerDesc, &sampleStateShadow);
}

void BillboardShader::initShader(const wchar_t* vs, const wchar_t* ps, const wchar_t* gs)
{
	initShader(vs, ps);
	loadGeometryShader(gs);
}

void BillboardShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix, ID3D11ShaderResourceView* texture, ID3D11ShaderResourceView* heightTex, ID3D11ShaderResourceView* scaleTex, XMFLOAT3 camPos, ID3D11ShaderResourceView* (&depthMaps)[MAX_LIGHTS][6], Light** light, int numLights)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	MatrixBufferType* dataPtr;
	XMMATRIX tworld, tview, tproj;

	// Transpose the matrices to prepare them for the shader.
	tworld = XMMatrixTranspose(worldMatrix);
	tview = XMMatrixTranspose(viewMatrix);
	tproj = XMMatrixTranspose(projectionMatrix);

	// Send matrix data
	result = deviceContext->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	dataPtr = (MatrixBufferType*)mappedResource.pData;
	dataPtr->world = tworld; 
	dataPtr->view = tview;
	dataPtr->projection = tproj;
	for (int i = 0; i < numLights; i++) {
		dataPtr->lightTypes[i] = light[i]->getType();

		// Point light view/proj matrix calculation
		if (light[i]->getType() == 0) {
			// Transpose projection matrix for hlsl
			XMMATRIX tLightProjectionMatrix = XMMatrixTranspose(light[i]->getProjectionMatrix());
			dataPtr->lightProjection[i] = tLightProjectionMatrix;

			// Store original light direction so we can restore it later
			XMFLOAT3 origDir = light[i]->getDirection();

			// Rotate the light so that we get one shadow map on each pos/neg axis, then gen view matrix
			for (int j = 0; j < 6; j++) {
				XMFLOAT3 curDir = POINT_LIGHT_DIRS[j];
				light[i]->setDirection(curDir.x, curDir.y, curDir.z);
				light[i]->generateViewMatrix();
				XMMATRIX tLightViewMatrix = XMMatrixTranspose(light[i]->getViewMatrix());
				dataPtr->lightView[i][j] = tLightViewMatrix;
			}
			// Restore original light direction
			light[i]->setDirection(origDir.x, origDir.y, origDir.z);
		}

		// Spot/dir light view matrix calculation
		else {
			// Transpose both matrices for gpu
			// Use ortho for directional and projection for spot
			light[i]->generateViewMatrix();
			XMMATRIX tLightViewMatrix = XMMatrixTranspose(light[i]->getViewMatrix());
			XMMATRIX tLightProjectionMatrix = (light[i]->getType() == 1 ? XMMatrixTranspose(light[i]->getOrthoMatrix()) : XMMatrixTranspose(light[i]->getProjectionMatrix()));
			dataPtr->lightView[i][0] = tLightViewMatrix;
			dataPtr->lightProjection[i] = tLightProjectionMatrix;
			// Fill out unused view matrices
			for (int j = 1; j < 6; j++) {
				dataPtr->lightView[i][j] = XMMATRIX();
			}
		}
	}
	// Fill out unused light matrices
	for (int i = numLights; i < MAX_LIGHTS; i++) {
		dataPtr->lightProjection[i] = XMMATRIX();
		for (int j = 1; j < 6; j++) {
			dataPtr->lightView[i][j] = XMMATRIX();
		}
	}
	deviceContext->Unmap(matrixBuffer, 0);
	deviceContext->GSSetConstantBuffers(0, 1, &matrixBuffer);

	result = deviceContext->Map(cameraBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	CameraBufferType* camPtr = (CameraBufferType*)mappedResource.pData;
	camPtr->camPos = camPos;
	camPtr->pad = 3.69f;
	deviceContext->Unmap(cameraBuffer, 0);
	deviceContext->GSSetConstantBuffers(1, 1, &cameraBuffer);

	// Set shader texture and sampler resource in the pixel shader.
	deviceContext->PSSetShaderResources(0, 1, &texture);
	for (int i = 0; i < MAX_LIGHTS; i++) {
		UINT startSlot = ((i * 6)) + 1;
		deviceContext->PSSetShaderResources(startSlot, 6, depthMaps[i]);
	}

	// Set samplers
	deviceContext->PSSetSamplers(0, 1, &sampleState);
	deviceContext->PSSetSamplers(1, 1, &sampleStateShadow);

	// Send heightmap info to VS to move vertexes up or down
	deviceContext->VSSetShaderResources(0, 1, &heightTex);
	deviceContext->VSSetShaderResources(1, 1, &scaleTex);
	deviceContext->VSSetSamplers(0, 1, &sampleState);
}