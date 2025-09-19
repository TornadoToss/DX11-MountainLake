// Point mesh
// One single point for billboarding
// Can be expanded across a grid of varying resolutions and sizes

#include "GridPointMesh.h"
#include <random>

GridPointMesh::GridPointMesh(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int res, float size)
{
	resolution = res;
	if (resolution < 0) resolution = 1;
	gridSize = size;
	initBuffers(device);
}

// Release resources
GridPointMesh::~GridPointMesh()
{
	BaseMesh::~BaseMesh();
}

// Based on provide dimensions and position, generate quad for orthographics rendering.
void GridPointMesh::initBuffers(ID3D11Device* device)
{
	VertexType* vertices;
	unsigned long* indices;
	float* pointScales;
	int index, i, j;
	float uvIncrement, posIncrement, xOff, yOff;
	D3D11_BUFFER_DESC vertexBufferDesc, indexBufferDesc;
	D3D11_SUBRESOURCE_DATA vertexData, indexData;
	
	// set up randomiser
	std::mt19937_64 mtRand(std::time(nullptr));

	vertexCount = resolution * resolution;
	indexCount = vertexCount;
	index = 0;

	uvIncrement = 1.0f / (resolution-1);
	posIncrement = gridSize / (resolution - 1);

	vertices = new VertexType[vertexCount];
	indices = new unsigned long[indexCount];

	if (resolution == 1) {
		//Load the vertex array with data.
		vertices[0].position = XMFLOAT3(0.0f, 0.0f, 0.0f);
		vertices[0].texture = XMFLOAT2(0.0f, 0.0f);
		vertices[0].normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

		//Load the index array with data.
		indices[0] = 0;
	}
	else {
		for (i = 0; i < resolution; i++) { // z
			for (j = 0; j < resolution; j++) { // x
				// Generate random offsets
				xOff = (float)(mtRand() % 500) / 1000.0f - 0.25f;
				yOff = (float)(mtRand() % 500) / 1000.0f - 0.25f;

				// Load the vertex array with data.
				vertices[index].position = XMFLOAT3(j*posIncrement + xOff*posIncrement, 0.0f, i*posIncrement + yOff*posIncrement);
				vertices[index].texture = XMFLOAT2(j*uvIncrement + xOff*uvIncrement, i*uvIncrement + yOff*uvIncrement);
				vertices[index].normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

				indices[index] = index;
				index++;
			}
		}
	}

	// Set up the description of the vertex buffer.
	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertexBufferDesc.CPUAccessFlags = 0;
	vertexBufferDesc.MiscFlags = 0;
	vertexBufferDesc.StructureByteStride = 0;
	// Give the subresource structure a pointer to the vertex data.
	vertexData.pSysMem = vertices;
	vertexData.SysMemPitch = 0;
	vertexData.SysMemSlicePitch = 0;
	// Now finally create the vertex buffer.
	device->CreateBuffer(&vertexBufferDesc, &vertexData, &vertexBuffer);

	// Set up the description of the index buffer.
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.CPUAccessFlags = 0;
	indexBufferDesc.MiscFlags = 0;
	indexBufferDesc.StructureByteStride = 0;
	// Give the subresource structure a pointer to the index data.
	indexData.pSysMem = indices;
	indexData.SysMemPitch = 0;
	indexData.SysMemSlicePitch = 0;
	// Create the index buffer.
	device->CreateBuffer(&indexBufferDesc, &indexData, &indexBuffer);

	// Release the arrays now that the vertex and index buffers have been created and loaded.
	delete[] vertices;
	vertices = 0;

	delete[] indices;
	indices = 0;
}

void GridPointMesh::sendData(ID3D11DeviceContext* deviceContext, D3D_PRIMITIVE_TOPOLOGY top)
{
	unsigned int stride;
	unsigned int offset;

	// Set vertex buffer stride and offset.
	stride = sizeof(VertexType);
	offset = 0;

	deviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
	deviceContext->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R32_UINT, 0);
	deviceContext->IASetPrimitiveTopology(top);
}
