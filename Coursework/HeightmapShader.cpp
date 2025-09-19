// tessellation shader.cpp
#include "HeightmapShader.h"

HeightmapShader::HeightmapShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"height_vs.cso", L"height_hs.cso", L"height_ds.cso", L"height_ps.cso");
}


HeightmapShader::~HeightmapShader()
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

	//Release base shader components
	BaseShader::~BaseShader();
}

void HeightmapShader::initShader(const wchar_t* vsFilename, const wchar_t* psFilename)
{
	// Load (+ compile) shader files
	loadVertexShader(vsFilename);
	loadPixelShader(psFilename);

	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader.
	D3D11_BUFFER_DESC matrixBufferDesc;
	matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
	matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrixBufferDesc.MiscFlags = 0;
	matrixBufferDesc.StructureByteStride = 0;

	renderer->CreateBuffer(&matrixBufferDesc, NULL, &matrixBuffer);

	D3D11_BUFFER_DESC tessBufferDesc;
	tessBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	tessBufferDesc.ByteWidth = sizeof(TessBufferType);
	tessBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	tessBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	tessBufferDesc.MiscFlags = 0;
	tessBufferDesc.StructureByteStride = 0;

	renderer->CreateBuffer(&tessBufferDesc, NULL, &tessBuffer);

	D3D11_BUFFER_DESC lightBufferDesc;
	lightBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	lightBufferDesc.ByteWidth = sizeof(LightBufferType);
	lightBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	lightBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	lightBufferDesc.MiscFlags = 0;
	lightBufferDesc.StructureByteStride = 0;
	renderer->CreateBuffer(&lightBufferDesc, NULL, &lightBuffer);
	lightBufferDesc.ByteWidth = sizeof(LightTypeNumBufType);
	renderer->CreateBuffer(&lightBufferDesc, NULL, &lightTypeNumBuffer);

	// Create texture sampler
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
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

void HeightmapShader::initShader(const wchar_t* vsFilename, const wchar_t* hsFilename, const wchar_t* dsFilename, const wchar_t* psFilename)
{
	// InitShader must be overwritten and it will load both vertex and pixel shaders + setup buffers
	initShader(vsFilename, psFilename);

	// Load other required shaders.
	loadHullShader(hsFilename);
	loadDomainShader(dsFilename);
}

void HeightmapShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix, bool dynamicTess, XMFLOAT4 tFactorsEdge, XMFLOAT2 tFactorsIn, XMFLOAT3 camPos, ID3D11ShaderResourceView* heightTex, ID3D11ShaderResourceView* (&depthMaps)[MAX_LIGHTS][6], Light** light, int numLights, bool doShadow)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	TessBufferType* tessPtr;

	// Transpose the matrices to prepare them for the shader.
	XMMATRIX tworld = XMMatrixTranspose(worldMatrix);
	XMMATRIX tview = XMMatrixTranspose(viewMatrix);
	XMMATRIX tproj = XMMatrixTranspose(projectionMatrix);

	// Lock the constant buffer so it can be written to.
	result = deviceContext->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	MatrixBufferType* dataPtr = (MatrixBufferType*)mappedResource.pData;
	dataPtr->world = tworld;// worldMatrix;
	dataPtr->view = tview;
	dataPtr->projection = tproj;
	for (int i = 0; i < numLights; i++) {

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
	deviceContext->DSSetConstantBuffers(0, 1, &matrixBuffer);
	deviceContext->HSSetConstantBuffers(1, 1, &matrixBuffer);

	// Send tessellation info to hull shader
	result = deviceContext->Map(tessBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	tessPtr = (TessBufferType*)mappedResource.pData;
	tessPtr->tEdgeFactors = tFactorsEdge;
	tessPtr->tCamDistances = tFactorsIn;
	tessPtr->camPos = camPos;
	tessPtr->pad = XMINT2(0, 0);
	tessPtr->dynamicTess = dynamicTess;
	deviceContext->Unmap(tessBuffer, 0);
	deviceContext->HSSetConstantBuffers(0, 1, &tessBuffer);

	// Send light data to pixel shader
	deviceContext->Map(lightBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	LightBufferType* lightPtr = (LightBufferType*)mappedResource.pData;
	for (int i = 0; i < numLights; i++) {
		LightStruct l;
		l.diffuse = light[i]->getDiffuseColour();
		l.direction = light[i]->getDirection();
		l.specular = light[i]->getSpecularColour();
		l.ambient = light[i]->getAmbientColour();
		l.attenuation = light[i]->getAttenuation();
		l.position = light[i]->getPosition();
		l.cone = light[i]->getCone();
		l.range = light[i]->getRange();
		l.type = light[i]->getType();
		lightPtr->l[i] = l;
	}
	for (int i = numLights; i < MAX_LIGHTS; i++) {
		LightStruct l;
		lightPtr->l[i] = l;
	}
	lightPtr->numLights = numLights;
	lightPtr->shadowToggle = doShadow;
	lightPtr->pad = XMINT2(0, 0);
	deviceContext->Unmap(lightBuffer, 0);
	deviceContext->PSSetConstantBuffers(0, 1, &lightBuffer);

	deviceContext->Map(lightTypeNumBuffer , 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	LightTypeNumBufType* lightTNPtr = (LightTypeNumBufType*)mappedResource.pData;
	lightTNPtr->camPos = camPos;
	lightTNPtr->pad = 9001; // it's over nine thousand!

	// Send heightmap and shadow maps to pixel shader
	// Also fill out light type info in this loop
	deviceContext->PSSetShaderResources(0, 1, &heightTex);
	for (int i = 0; i < MAX_LIGHTS; i++) {
		UINT startSlot = ((i*6)) +1;
		deviceContext->PSSetShaderResources(startSlot, 6, depthMaps[i]);

		lightTNPtr->lightTypes[i] = light[i]->getType();
	}
	deviceContext->Unmap(lightTypeNumBuffer, 0);
	deviceContext->DSSetConstantBuffers(1, 1, &lightTypeNumBuffer);

	// Set samplers
	deviceContext->PSSetSamplers(0, 1, &sampleState);
	deviceContext->PSSetSamplers(1, 1, &sampleStateShadow);

	// Send heightmap to domain and vertex shader
	deviceContext->DSSetShaderResources(0, 1, &heightTex);
	deviceContext->DSSetSamplers(0, 1, &sampleState);
	deviceContext->VSSetShaderResources(0, 1, &heightTex);
	deviceContext->VSSetSamplers(0, 1, &sampleState);
}