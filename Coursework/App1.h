// Application.h
#ifndef _APP1_H
#define _APP1_H

#include "DXF.h"
// Shader classes
#include "TextureShader.h"
#include "PBRShader.h"
#include "motionBlurShader.h"
#include "HeightmapShader.h"
#include "DepthShader.h"
#include "WaveShader.h"
#include "BillboardShader.h"
#include "DilationShader.h"
#include "DepthFieldShader.h"
#include "PositionShader.h"
#include "ShadowShader.h"

// Others
#include "TessellatedPlane.h"
#include "GridPointMesh.h"
#include "StructHelper.h"
#include "ShadowMap.h"

class App1 : public BaseApplication
{
public:

	App1();
	~App1();
	void init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input* in, bool VSYNC, bool FULL_SCREEN);
	bool frame();

protected:
	bool render();
	void depthPass();
	void depthDrawFunc(XMMATRIX world, XMMATRIX view, XMMATRIX projection);
	RenderTexture* firstPass();
	RenderTexture* depthOfField(RenderTexture* read);
	bool finalPass(RenderTexture* read);

	void gui();
	void waveGui(int waveNum);
	void addWave();
	void removeWave(int waveNum);

	void addLight();
	void removeLight(int lightNum);

private:
	// Shader classes
	TextureShader* texShader;
	PBRShader* pbrShader;
	BlurShader* blurShader;
	HeightmapShader* tessShader;
	DepthShader* depthShader;
	WaveShader* waveShader;
	BillboardShader* billShader;
	DilationShader* dilationShader;
	DepthFieldShader* dofShader;
	PositionShader* posShader;
	ShadowShader* shadowShader;

	// Meshes/models
	TessellatedPlane* tessPlane;
	PlaneMesh* nonTessPlane;
	OrthoMesh* omFullscreen;
	OrthoMesh* omTopRight;
	SphereMesh* sphere;
	CubeMesh* cube;
	GridPointMesh* gridPoint;
	AModel* rock;
	AModel* bushboard;

	// Render Textures
	RenderTexture* firstTexture;
	RenderTexture* blurTexture;
	RenderTexture* dilateTexture;
	RenderTexture* dofTexture;
	RenderTexture* lastFrame;
	RenderTexture* camDepthRT;

	// Light array & data
	Light* lights[MAX_LIGHTS];
	int numLights = 1;
	ShadowMap* shadowMaps[MAX_LIGHTS][6];
	ID3D11ShaderResourceView* depthMaps[MAX_LIGHTS][6];

	// Other lighting
	XMFLOAT3 tempAlbedo = XMFLOAT3(1.0f, 0.0f, 0.0f);
	float tempRough = 1.0f;
	float tempMetal = 0.0f;
	float tempScale = 1.0f;
	bool doShowLights = true;
	bool doShadow = true;
	bool doSRVDebug = false;
	XMINT2 debugDisplaySRV = XMINT2(0, 0);

	// Waves
	Wave waves[8];
	int numWaves;
	float elapsedTime = 0.0f;

	// Post-processing
	//ShadowMap* camDepth;
	ID3D11ShaderResourceView* camPosSRV;
	int blurSize = 2;
	float blurSeparation = 2.25f;
	int dilateSize = 2;
	float dilateSep = 2.25f;
	bool doDepthField = false;

	// Tessellation
	bool doDynamicTess = true;
	XMFLOAT4 XMTFactorsEdge = XMFLOAT4(4, 4, 4, 4);
	// Note: TessellationCamDistance also controls inside tess factor when not doing dynamic tessellation
	XMFLOAT2 TessellationCamDistance = XMFLOAT2(15, 50);
	XMINT2 screenDimensions;
	
	// Misc
	const XMFLOAT3 rockPos[5] = { XMFLOAT3(54.9f, 9.05f, 13.2f), XMFLOAT3(41.2f, 9.05f, 17.6f), XMFLOAT3(5.8f, 9.05f, 47.2f), XMFLOAT3(50.9f, 8.75f, 86.3f), XMFLOAT3(82.3f, 9.05f, 45.1f) };
	const XMFLOAT3 bushPos[2] = { XMFLOAT3(49.9f, 9.05f, 8.2f), XMFLOAT3(41.2f, 8.5f, 78.6f) };
	const float bushRot[2] = { 0.34, 2.95 };
	bool doRenderGrass = true;
};

#endif