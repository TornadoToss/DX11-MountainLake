// Point mesh
// One single point for billboarding
// Can be expanded across a grid of varying resolutions and sizes
#include "BaseMesh.h"

using namespace DirectX;

class GridPointMesh : public BaseMesh
{

public:
	GridPointMesh(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int res, float size);
	~GridPointMesh();

	void sendData(ID3D11DeviceContext* deviceContext, D3D_PRIMITIVE_TOPOLOGY top = D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
protected:
	void initBuffers(ID3D11Device* device);
	int resolution;
	float gridSize;
};
