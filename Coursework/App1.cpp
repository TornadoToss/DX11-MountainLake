#include "App1.h"

App1::App1()
{
}

void App1::init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input *in, bool VSYNC, bool FULL_SCREEN)
{
	// Call super/parent init function (required!)
	BaseApplication::init(hinstance, hwnd, screenWidth, screenHeight, in, VSYNC, FULL_SCREEN);

	// Load texture
	textureMgr->loadTexture(L"light", L"res/DefaultDiffuse.png");
	textureMgr->loadTexture(L"heightmap", L"res/height2.png");
	textureMgr->loadTexture(L"scalemap", L"res/scalemap.png");
	textureMgr->loadTexture(L"grass", L"res/grass.png");
	textureMgr->loadTexture(L"water", L"res/water.png");
	textureMgr->loadTexture(L"rocktex", L"res/ac_stone_alb.png");
	textureMgr->loadTexture(L"bushboard", L"res/bushboard_alb.png");
	

	// Initalise meshes
	tessPlane = new TessellatedPlane(renderer->getDevice(), renderer->getDeviceContext());
	nonTessPlane = new PlaneMesh(renderer->getDevice(), renderer->getDeviceContext());
	sphere = new SphereMesh(renderer->getDevice(), renderer->getDeviceContext());
	cube = new CubeMesh(renderer->getDevice(), renderer->getDeviceContext());
	gridPoint = new GridPointMesh(renderer->getDevice(), renderer->getDeviceContext(), 125, 99.0f);
	omFullscreen = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth, screenHeight);
	omTopRight = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth / 4, screenHeight / 4, screenWidth / 2.7f, screenHeight / 2.7f);
	rock = new AModel(renderer->getDevice(), "res/acrock.obj");
	bushboard = new AModel(renderer->getDevice(), "res/bushboard.obj");
	

	// Initialise render textures
	firstTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	blurTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	dilateTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	dofTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	camDepthRT = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);


	// Initalise shaders
	texShader = new TextureShader(renderer->getDevice(), hwnd);
	pbrShader = new PBRShader(renderer->getDevice(), hwnd);
	blurShader = new BlurShader(renderer->getDevice(), hwnd);
	tessShader = new HeightmapShader(renderer->getDevice(), hwnd);
	depthShader = new DepthShader(renderer->getDevice(), hwnd);
	waveShader = new WaveShader(renderer->getDevice(), hwnd);
	billShader = new BillboardShader(renderer->getDevice(), hwnd);
	dilationShader = new DilationShader(renderer->getDevice(), hwnd);
	dofShader = new DepthFieldShader(renderer->getDevice(), hwnd);
	posShader = new PositionShader(renderer->getDevice(), hwnd);
	shadowShader = new ShadowShader(renderer->getDevice(), hwnd);

	int sceneWidth = 150;
	int sceneHeight = 100;
	// Initialise light array and individual lights
	for (int i = 0; i < MAX_LIGHTS; i++) {
		lights[i] = new Light();
		lights[i]->generateOrthoMatrix(sceneWidth, sceneHeight, SCREEN_NEAR, SCREEN_DEPTH);
		lights[i]->generateProjectionMatrix(SCREEN_NEAR, SCREEN_DEPTH);
	}

	lights[0]->setDirection(1.0f, -0.7f, 1.0f);
	lights[0]->setPosition(0.0f, 40.0f, 0.0f);
	lights[0]->setDiffuseColour(0.6f, 0.45f, 0.45f, 1.0f);
	lights[0]->setSpecularColour(0.f, 0.f, 0.f, 1.0f);
	lights[0]->setAmbientColour(0.1f, 0.06f, 0.06f, 1.0f);
	lights[0]->setType(1); // directional

	lights[1]->setDirection(1.0f, -0.7f, 1.0f);
	lights[1]->setPosition(47.0f, 12.0f, 11.5f);
	lights[1]->setDiffuseColour(0.0f, 0.3f, 1.0f, 1.0f);
	lights[1]->setSpecularColour(0.0f, 0.3f, 1.0f, 1.0f);
	lights[1]->setAmbientColour(0.04f, 0.04f, 0.09f, 1.0f);
	lights[1]->setAttenuation(XMFLOAT3(0.25f, 0.125f, 0.0f));
	lights[1]->setType(0); // point
	numLights = 2;

	// Initialise waves
	waves[0].steep = 0.75;
	waves[0].wavelength = 20;
	waves[1].steep = 0.75;
	waves[1].wavelength = 12;
	waves[1].direction = XMFLOAT2(0.1f, 1.0f);
	waves[2].steep = 0.3;
	waves[2].wavelength = 25;
	waves[2].direction = XMFLOAT2(0.7f, 0.2f);
	waves[3].steep = 0.2;
	waves[3].wavelength = 7;
	waves[3].direction = XMFLOAT2(0.2f, 0.7f);
	numWaves = 4;

	// Initialise shadow maps
	int shadowmapWidth = 2048;
	int shadowmapHeight = 2048;
	for (int i = 0; i < size(lights); i++) { 
		for (int j = 0; j < 6; j++) {
			shadowMaps[i][j] = new ShadowMap(renderer->getDevice(), shadowmapWidth, shadowmapHeight);
		}
	}

	// Adjust camera initial position
	camera->setPosition(50.0f, 15.0f, 0.0f);

	// Store screen dimensions for post processing reasons
	screenDimensions.x = screenWidth; screenDimensions.y = screenHeight;
}

App1::~App1()
{
	// Run base application deconstructor
	BaseApplication::~BaseApplication();
}

bool App1::frame()
{
	// Process any lights to be removed
	for (int i = 0; i < numLights; i++) {
		if (lights[i]->removalFlag == true) removeLight(i);
	}
	if (elapsedTime < 0) elapsedTime = 0; // fix for negative timer bug
	elapsedTime += timer->getTime();

	XMMATRIX renpr = renderer->getProjectionMatrix();
	XMMATRIX lightpr = lights[0]->getProjectionMatrix();

	bool result;

	result = BaseApplication::frame();
	if (!result)
	{
		return false;
	}
	
	// Render the graphics.
	result = render();
	if (!result)
	{
		return false;
	}

	return true;
}

bool App1::render()
{
	RenderTexture* prevPass;

	// Render scene
	depthPass();
	prevPass = firstPass();

	// Force disable wireframe for post processing,
	// so that we don't just render the orthomesh wireframe
	renderer->setWireframeMode(false);

	// Use first pass/motion blur texture to apply depth of field if option enabled
	if (doDepthField) {
		prevPass = depthOfField(prevPass);
	}

	// Render last pass to screen
	return finalPass(prevPass);
}

void App1::depthDrawFunc(XMMATRIX world, XMMATRIX view, XMMATRIX projection)
{
	// heightmap
	// render untessellated plane for performance (as opposed to rendering potentially
	// millions of polygons up to 24 times for a slight increase in shadow accuracy. good tradeoff)
	world = renderer->getWorldMatrix();
	nonTessPlane->sendData(renderer->getDeviceContext());
	depthShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection, textureMgr->getTexture(L"heightmap"));
	depthShader->render(renderer->getDeviceContext(), nonTessPlane->getIndexCount());

	// water
	// ignore everything i just said about tessellation
	world = XMMatrixTranslation(0.f, 8.0f, 0.f);
	world *= XMMatrixScaling(1.f, 0.5f, 1.f);
	tessPlane->sendData(renderer->getDeviceContext(), D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
	waveShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection, TessellationCamDistance, camera->getPosition(), textureMgr->getTexture(L"water"), depthMaps, lights, numLights, doShadow, 1, waves, numWaves, elapsedTime);
	waveShader->render(renderer->getDeviceContext(), tessPlane->getIndexCount());

	// rocks
	for (int i = 0; i < 5; i++) {
		float scaleFactor = (3 + (i * 0.3f));
		world = XMMatrixTranslation(rockPos[i].x, rockPos[i].y, rockPos[i].z);
		world = XMMatrixMultiply(XMMatrixScaling(scaleFactor, scaleFactor, scaleFactor), world);
		rock->sendData(renderer->getDeviceContext());
		depthShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection);
		depthShader->render(renderer->getDeviceContext(), rock->getIndexCount());
	}

	// bushboards
	for (int i = 0; i < 2; i++) {
		float sF = (2.5 + (i * 0.7f));
		world = XMMatrixTranslation(bushPos[i].x, bushPos[i].y, bushPos[i].z);
		XMMATRIX transformMatrix = XMMatrixMultiply(XMMatrixScaling(sF, sF, sF), XMMatrixRotationY(bushRot[i]));
		world = XMMatrixMultiply(transformMatrix, world);
		bushboard->sendData(renderer->getDeviceContext());
		depthShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection);
		depthShader->render(renderer->getDeviceContext(), bushboard->getIndexCount());
	}
}

void App1::depthPass()
{
	// Get depth information from every light that exists (for shadows)
	for (int i = 0; i < numLights; i++) {
		XMMATRIX lightViewMatrix, lightProjMatrix, worldMatrix;

		// Point light shadow map generation
		if (lights[i]->getType() == 0) {
			// Store original light direction so we can restore it later
			XMFLOAT3 origDir = lights[i]->getDirection();

			// Rotate the light so that we get one shadow map on each pos/neg axis, then gen view matrix
			for (int j = 0; j < 6; j++) {
				shadowMaps[i][j]->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());
				XMFLOAT3 curDir = POINT_LIGHT_DIRS[j];
				lights[i]->setDirection(curDir.x, curDir.y, curDir.z);
				lights[i]->generateViewMatrix();
				worldMatrix = renderer->getWorldMatrix();
				lightViewMatrix = lights[i]->getViewMatrix();
				lightProjMatrix = lights[i]->getProjectionMatrix();
				depthDrawFunc(worldMatrix, lightViewMatrix, lightProjMatrix);
				depthMaps[i][j] = shadowMaps[i][j]->getDepthMapSRV();
				renderer->setBackBufferRenderTarget();
				renderer->resetViewport();
			}
			// Restore original light direction
			lights[i]->setDirection(origDir.x, origDir.y, origDir.z);
		}

		// Spot/dir light shadow map generation
		else {
			// Transpose both matrices for gpu
			// Use ortho for directional and projection for spot
			shadowMaps[i][0]->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());

			// This code is meant to rotate a directional light around the scene center.
			// As far as I can tell, it does, but then it doesn't work anyway.
			// I don't know.
			if (lights[i]->getType() == 1) {
				//XMFLOAT3 origPos = lights[i]->getPosition();
				//XMFLOAT3 lookAt = XMFLOAT3(50.0f, 40.0f, 50.0f);
				//XMFLOAT3 lightDir = lights[i]->getDirection();
				//lightDir = XMFLOAT3(-lightDir.x * 50, 0, -lightDir.z * 50);
				//XMVECTOR center = XMLoadFloat3(&lookAt);
				//XMVECTOR dirVec = XMLoadFloat3(&lightDir);
				//dirVec = XMVector3Normalize(dirVec);
				//XMVECTOR finalPos = XMVectorAdd(center, dirVec);
				//XMFLOAT3 newPos; XMStoreFloat3(&newPos, finalPos);
				//lights[i]->setPosition(newPos.x, newPos.y, newPos.z);
				lights[i]->generateViewMatrix();
				//lights[i]->setPosition(origPos.x, origPos.y, origPos.z);
			}
			else {
				lights[i]->generateViewMatrix();
			}
			worldMatrix = renderer->getWorldMatrix();
			lightViewMatrix = lights[i]->getViewMatrix();
			lightProjMatrix = (lights[i]->getType() == 1 ? lights[i]->getOrthoMatrix() : lights[i]->getProjectionMatrix()); // ortho for dir, proj for spot
			depthDrawFunc(worldMatrix, lightViewMatrix, lightProjMatrix);

			depthMaps[i][0] = shadowMaps[i][0]->getDepthMapSRV();
			renderer->setBackBufferRenderTarget();
			renderer->resetViewport();
			// Fill out unused depth maps with nullptr
			for (int j = 1; j < 6; j++) {
				depthMaps[i][j] = nullptr;
			}
		}
	}
	// Fill out unused light views with nullptr
	for (int i = numLights; i < MAX_LIGHTS; i++) {
		for (int j = 0; j < 6; j++) {
			depthMaps[i][j] = nullptr;
		}
	}
	// We need depth information from the camera if we're doing Depth of Field
	if (doDepthField) {
		camDepthRT->setRenderTarget(renderer->getDeviceContext());
		camDepthRT->clearRenderTarget(renderer->getDeviceContext(), 1.0f, 1.0f, 0.0f, 1.0f);

		XMMATRIX world = renderer->getWorldMatrix();
		XMMATRIX view = camera->getViewMatrix();
		XMMATRIX projection = renderer->getProjectionMatrix();

		// heightmap
		nonTessPlane->sendData(renderer->getDeviceContext());
		posShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection, textureMgr->getTexture(L"heightmap"));
		posShader->render(renderer->getDeviceContext(), nonTessPlane->getIndexCount());

		//gridPoint->sendData(renderer->getDeviceContext());
		//billShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection, textureMgr->getTexture(L"grass"), textureMgr->getTexture(L"heightmap"), textureMgr->getTexture(L"scalemap"), camera->getPosition(), depthMaps, lights, numLights);
		//billShader->render(renderer->getDeviceContext(), gridPoint->getIndexCount());

		// water
		world = XMMatrixTranslation(0.f, 8.0f, 0.f);
		world *= XMMatrixScaling(1.f, 0.5f, 1.f);
		tessPlane->sendData(renderer->getDeviceContext(), D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
		waveShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection, TessellationCamDistance, camera->getPosition(), textureMgr->getTexture(L"water"), depthMaps, lights, numLights, doShadow, 2, waves, numWaves, elapsedTime);
		waveShader->render(renderer->getDeviceContext(), tessPlane->getIndexCount());

		// rocks
		for (int i = 0; i < 5; i++) {
			float scaleFactor = (3 + (i * 0.3f));
			world = XMMatrixTranslation(rockPos[i].x, rockPos[i].y, rockPos[i].z);
			world = XMMatrixMultiply(XMMatrixScaling(scaleFactor, scaleFactor, scaleFactor), world);
			rock->sendData(renderer->getDeviceContext());
			posShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection);
			posShader->render(renderer->getDeviceContext(), rock->getIndexCount());
		}

		// bushboards
		for (int i = 0; i < 2; i++) {
			float sF = (2.5 + (i * 0.7f));
			world = XMMatrixTranslation(bushPos[i].x, bushPos[i].y, bushPos[i].z);
			XMMATRIX transformMatrix = XMMatrixMultiply(XMMatrixScaling(sF, sF, sF), XMMatrixRotationY(bushRot[i]));
			world = XMMatrixMultiply(transformMatrix, world);
			bushboard->sendData(renderer->getDeviceContext());
			posShader->setShaderParameters(renderer->getDeviceContext(), world, view, projection);
			posShader->render(renderer->getDeviceContext(), bushboard->getIndexCount());
		}

		camPosSRV = camDepthRT->getShaderResourceView();
		renderer->setBackBufferRenderTarget();
		renderer->resetViewport();
	}
}

RenderTexture* App1::firstPass()
{
	// Clear the scene. (default blue colour)
	firstTexture->setRenderTarget(renderer->getDeviceContext());
	firstTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 0.5f, 1.0f, 1.0f);

	// Generate the view matrix based on the camera's position.
	camera->update();

	// Get the world, view, projection, and ortho matrices from the camera and Direct3D objects.
	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX viewMatrix = camera->getViewMatrix();
	XMMATRIX projectionMatrix = renderer->getProjectionMatrix();

	tessPlane->sendData(renderer->getDeviceContext(), D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
	tessShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, doDynamicTess, XMTFactorsEdge, TessellationCamDistance, camera->getPosition(), textureMgr->getTexture(L"heightmap"), depthMaps, lights, numLights, doShadow);
	tessShader->render(renderer->getDeviceContext(), tessPlane->getIndexCount());

	if (doRenderGrass) {
		gridPoint->sendData(renderer->getDeviceContext());
		billShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, textureMgr->getTexture(L"grass"), textureMgr->getTexture(L"heightmap"), textureMgr->getTexture(L"scalemap"), camera->getPosition(), depthMaps, lights, numLights);
		billShader->render(renderer->getDeviceContext(), gridPoint->getIndexCount());
	}

	worldMatrix = XMMatrixTranslation(0.f, 8.0f, 0.f);
	worldMatrix *= XMMatrixScaling(1.f, 0.5f, 1.f);
	tessPlane->sendData(renderer->getDeviceContext(), D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
	waveShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, TessellationCamDistance, camera->getPosition(), textureMgr->getTexture(L"water"), depthMaps, lights, numLights, doShadow, 0, waves, numWaves, elapsedTime);
	waveShader->render(renderer->getDeviceContext(), tessPlane->getIndexCount());

	for (int i = 0; i < 5; i++) {
		float scaleFactor = (3 + (i * 0.3f));
		worldMatrix = XMMatrixTranslation(rockPos[i].x, rockPos[i].y, rockPos[i].z);
		worldMatrix = XMMatrixMultiply(XMMatrixScaling(scaleFactor,scaleFactor,scaleFactor), worldMatrix);
		rock->sendData(renderer->getDeviceContext());
		shadowShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, XMMatrixRotationY(0), textureMgr->getTexture(L"rocktex"), camera->getPosition(), depthMaps, lights, numLights, doShadow);
		shadowShader->render(renderer->getDeviceContext(), rock->getIndexCount());
	}

	for (int i = 0; i < 2; i++) {
		float sF = (2.5 + (i * 0.7f));
		worldMatrix = XMMatrixTranslation(bushPos[i].x, bushPos[i].y, bushPos[i].z);
		XMMATRIX rotationMatrix = XMMatrixRotationY(bushRot[i]);
		XMMATRIX transformMatrix = XMMatrixMultiply(XMMatrixScaling(sF, sF, sF), rotationMatrix);
		worldMatrix = XMMatrixMultiply(transformMatrix, worldMatrix);
		bushboard->sendData(renderer->getDeviceContext());
		shadowShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, rotationMatrix, textureMgr->getTexture(L"bushboard"), camera->getPosition(), depthMaps, lights, numLights, doShadow);
		shadowShader->render(renderer->getDeviceContext(), bushboard->getIndexCount());
	}

	// Render lights
	if (doShowLights) {
		sphere->sendData(renderer->getDeviceContext());
		for (int i = 0; i < numLights; i++) {
			worldMatrix = renderer->getWorldMatrix();
			worldMatrix = XMMatrixTranslation(lights[i]->getPosition().x, lights[i]->getPosition().y, lights[i]->getPosition().z);
			texShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, viewMatrix, projectionMatrix, textureMgr->getTexture(L"light"));
			texShader->render(renderer->getDeviceContext(), sphere->getIndexCount());
		}
	}

	renderer->setBackBufferRenderTarget();
	return firstTexture;
}

RenderTexture* App1::depthOfField(RenderTexture* read)
{
	XMMATRIX worldMatrix, baseViewMatrix, orthoMatrix;

	blurTexture->setRenderTarget(renderer->getDeviceContext());
	blurTexture->clearRenderTarget(renderer->getDeviceContext(), 1.0f, 1.0f, 0.0f, 1.0f);

	worldMatrix = renderer->getWorldMatrix();
	baseViewMatrix = camera->getOrthoViewMatrix();
	orthoMatrix = blurTexture->getOrthoMatrix();

	// Render box blur
	renderer->setZBuffer(false);
	omFullscreen->sendData(renderer->getDeviceContext());
	blurShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, read->getShaderResourceView(), blurSeparation, blurSize, screenDimensions);
	blurShader->render(renderer->getDeviceContext(), omFullscreen->getIndexCount());

	// Dilate box blur
	dilateTexture->setRenderTarget(renderer->getDeviceContext());
	dilateTexture->clearRenderTarget(renderer->getDeviceContext(), 1.0f, 1.0f, 0.0f, 1.0f);
	dilationShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, blurTexture->getShaderResourceView(), dilateSep, dilateSize, screenDimensions);
	dilationShader->render(renderer->getDeviceContext(), omFullscreen->getIndexCount());
	renderer->setZBuffer(true);

	// Merge focus and near/far textures
	dofTexture->setRenderTarget(renderer->getDeviceContext());
	dofTexture->clearRenderTarget(renderer->getDeviceContext(), 1.0f, 1.0f, 0.0f, 1.0f);
	dofShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, read->getShaderResourceView(), blurTexture->getShaderResourceView(), dilateTexture->getShaderResourceView(), camPosSRV, camera->getPosition());
	dofShader->render(renderer->getDeviceContext(), omFullscreen->getIndexCount());
	renderer->setZBuffer(true);

	// Reset the render target back to the original back buffer and not the render to texture anymore.
	renderer->setBackBufferRenderTarget();
	return dofTexture;
}

bool App1::finalPass(RenderTexture* read)
{	
	//return true;
	// Clear the scene. (default blue colour)
	renderer->beginScene(0.39f, 0.98f, 0.7f, 1.0f);

	// RENDER THE RENDER TEXTURE SCENE
	// Requires 2D rendering and an ortho mesh.
	renderer->setZBuffer(false);
	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX orthoMatrix = renderer->getOrthoMatrix();  // ortho matrix for 2D rendering
	XMMATRIX orthoViewMatrix = camera->getOrthoViewMatrix();	// Default camera position for orthographic rendering

	omFullscreen->sendData(renderer->getDeviceContext());
	texShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, read->getShaderResourceView());
	texShader->render(renderer->getDeviceContext(), omFullscreen->getIndexCount());
	renderer->setZBuffer(true);

	if (doSRVDebug) {
		omTopRight->sendData(renderer->getDeviceContext());
		texShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, depthMaps[debugDisplaySRV.x][debugDisplaySRV.y], true);
		texShader->render(renderer->getDeviceContext(), omTopRight->getIndexCount());
	}
	renderer->setZBuffer(true);

	// Render GUI
	gui();

	// Present the rendered scene to the screen.
	renderer->endScene();
	return true;
}

void App1::gui()
{
	// Force turn off unnecessary shader stages.
	renderer->getDeviceContext()->GSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->HSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->DSSetShader(NULL, NULL, 0);

	// Build UI
	ImGui::Text("FPS: %.2f", timer->getFPS());
	ImGui::Checkbox("Wireframe mode", &wireframeToggle);
	ImGui::Checkbox("Light depth view render", &doSRVDebug);
	if (doSRVDebug) {
		ImGui::SliderInt("Debug Light", &debugDisplaySRV.x, 0, 3);
		ImGui::SliderInt("Debug View", &debugDisplaySRV.y, 0, 5);
	}
	ImGui::Checkbox("Render grass", &doRenderGrass);

	if (ImGui::CollapsingHeader("Tessellation UI")) {
		ImGui::Indent(6.0f);
		if (ImGui::Checkbox("Dynamic Tessellation", &doDynamicTess)) {
			TessellationCamDistance = doDynamicTess ? XMFLOAT2(10.0f, 60.0f) : XMFLOAT2(4.0f, 4.0f);
		}
		if (doDynamicTess) {
			ImGui::SliderFloat2("Min/Max camera distance", &TessellationCamDistance.x, 1, 100);
		}
		else {
			ImGui::SliderFloat4("Edge Tess Factors", &XMTFactorsEdge.x, 1, 32);
			ImGui::SliderFloat2("Inside Tess Factors", &TessellationCamDistance.x, 1, 32);
		}
		ImGui::Unindent(6.0f);
	}

	if (ImGui::CollapsingHeader("PBR Sphere UI")) {
		ImGui::Indent(6.0f);
		ImGui::SliderFloat("PBR Metalness", &tempMetal, 0.0f, 1.0f);
		ImGui::SliderFloat("PBR Roughness", &tempRough, 0.0f, 1.0f);
		ImGui::SliderFloat("PBR Light Scale", &tempScale, 1.0f, 500.0f);
		ImGui::ColorPicker3("PBR Albedo", &tempAlbedo.x);
		ImGui::Unindent(6.0f);
	}

	if (ImGui::CollapsingHeader("Post Processing UI")) {
		ImGui::Indent(6.0f);
		ImGui::Checkbox("DoF", &doDepthField);
		ImGui::SliderInt("Blur Size", &blurSize, 0.0f, 4.0f);
		ImGui::SliderFloat("Blur Separation", &blurSeparation, 1.0f, 5.0f);
		ImGui::SliderInt("Dilate Size", &dilateSize, 0.0f, 4.0f);
		ImGui::SliderFloat("Dilate Separation", &dilateSep, 1.0f, 5.0f);
		ImGui::Unindent(6.0f);
	}

	if (ImGui::CollapsingHeader("Light UI")) {
		ImGui::Indent(6.0f);
		ImGui::Checkbox("Render light bulbs", &doShowLights);
		ImGui::Checkbox("Shadow calculation", &doShadow);
		if (numLights < MAX_LIGHTS) { if (ImGui::Button("Add Light")) { addLight(); }; };
		for (int i = 0; i < numLights; i++) {
			lights[i]->lightGui(i);
		}
		ImGui::Unindent(6.0f);
	}

	if (ImGui::CollapsingHeader("Wave UI")) {
		ImGui::Indent(6.0f);
		if (numWaves < MAX_WAVES) { if (ImGui::Button("Add Wave")) { addWave(); }; };
		for (int i = 0; i < numWaves; i++) {
			waveGui(i);
		}
		ImGui::Unindent(6.0f);
	}
	// Render UI
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void App1::waveGui(int waveNum)
{
	if (ImGui::CollapsingHeader(("Wave #" + std::to_string(waveNum + 1)).c_str())) {
		ImGui::PushID(waveNum);
		ImGui::SliderFloat("Steepness", &waves[waveNum].steep, 0, 1);
		ImGui::SliderFloat("Wavelength", &waves[waveNum].wavelength, 0.1, 30);
		ImGui::SliderFloat2("Direction", &waves[waveNum].direction.x, -1, 1);
		ImGui::PopID();
	}
}

void App1::addWave()
{
	if (numWaves == MAX_WAVES) return;
	numWaves++;
	int idx = numWaves - 1;
	waves[idx].steep = 0.2f;
	waves[idx].wavelength = 10.0f;
	waves[idx].direction = XMFLOAT2(0.2f, 0.8f);
}

void App1::removeWave(int waveNum)
{
	if (numWaves == 0) return; // should never be triggered
	for (int i = waveNum; i < numWaves; i++) {
		waves[i] = waves[i + 1];
	}
	numWaves--;
}

void App1::addLight()
{
	if (numLights == MAX_LIGHTS) return;
	numLights++;
	int idx = numLights - 1;
	lights[idx]->setDiffuseColour(0.0f, 1.0f, 0.0f, 1.0f);
	lights[idx]->setDirection(-0.7f, -0.7f, 0.0f);
}

void App1::removeLight(int lightNum)
{
	if (numLights == 0) return; // should never be triggered
	lights[lightNum]->removalFlag = false;
	for (int i = lightNum; i < numLights-1; i++) {
		*lights[i] = *lights[i + 1];
	}
	numLights--;
}