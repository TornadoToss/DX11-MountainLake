// Light class
// Holds data that represents a single light source
#include "light.h"
#include "imGUI/imgui.h"
#include <string>

// create view matrix, based on light position and lookat. Used for shadow mapping.
void Light::generateViewMatrix()
{
	// default up vector
	XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);
	if (direction.y == 1 || (direction.x == 0 && direction.z == 0))
	{
		up = XMVectorSet(0.0f, 0.0f, 1.0f, 1.0);
	}
	else if (direction.y == -1 || (direction.x == 0 && direction.z == 0))
	{
		up = XMVectorSet(0.0f, 0.0f, -1.0f, 1.0);
	}
	//XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);
	XMVECTOR dir = XMVectorSet(direction.x, direction.y, direction.z, 1.0f);
	XMVECTOR right = XMVector3Cross(dir, up);
	up = XMVector3Cross(right, dir);
	// Create the view matrix from the three vectors.
	viewMatrix = XMMatrixLookAtLH(position, position + dir, up);
}

// Create a projection matrix for the (point) light source. Used in shadow mapping.
void Light::generateProjectionMatrix(float screenNear, float screenFar)
{
	float fieldOfView, screenAspect;

	// Setup field of view and screen aspect for a square light source.
	fieldOfView = (float)XM_PI / 2.0f;
	screenAspect = 1.0f;

	// Create the projection matrix for the light.
	projectionMatrix = XMMatrixPerspectiveFovLH(fieldOfView, screenAspect, screenNear, screenFar);
}

// Create orthomatrix for (directional) light source. Used in shadow mapping.
void Light::generateOrthoMatrix(float screenWidth, float screenHeight, float near, float far)
{
	orthoMatrix = XMMatrixOrthographicLH(screenWidth, screenHeight, near, far);
}

void Light::setAmbientColour(float red, float green, float blue, float alpha)
{
	ambientColour = XMFLOAT4(red, green, blue, alpha);
}


void Light::setDiffuseColour(float red, float green, float blue, float alpha)
{
	diffuseColour = XMFLOAT4(red, green, blue, alpha);
}

void Light::setDirection(float x, float y, float z)
{
	direction = XMFLOAT3(x, y, z);
}

void Light::setSpecularColour(float red, float green, float blue, float alpha)
{
	specularColour = XMFLOAT4(red, green, blue, alpha);
}

void Light::setSpecularPower(float power)
{
	specularPower = power;
}

void Light::setPosition(float x, float y, float z)
{
	position = XMVectorSet(x, y, z, 1.0f);
}

XMFLOAT4 Light::getAmbientColour()
{
	return ambientColour;
}

XMFLOAT4 Light::getDiffuseColour()
{
	return diffuseColour;
}


XMFLOAT3 Light::getDirection()
{
	return direction;
}

XMFLOAT4 Light::getSpecularColour()
{
	return specularColour;
}


float Light::getSpecularPower()
{
	return specularPower;
}

XMFLOAT3 Light::getPosition()
{
	XMFLOAT3 temp(XMVectorGetX(position), XMVectorGetY(position), XMVectorGetZ(position));
	return temp;
}

void Light::setLookAt(float x, float y, float z)
{
	lookAt = XMVectorSet(x, y, z, 1.0f);
}

void Light::setType(int t)
{
	if (t < 0 || t > 2) return;
	type = t;
}

void Light::setAttenuation(XMFLOAT3 at)
{
	attenuation = at;
}

XMMATRIX Light::getViewMatrix()
{
	return viewMatrix;
}

XMMATRIX Light::getProjectionMatrix()
{
	return projectionMatrix;
}

XMMATRIX Light::getOrthoMatrix()
{
	return orthoMatrix;
}

int Light::getType() {
	return type;
}

float Light::getRange() {
	return range;
}

XMFLOAT3 Light::getAttenuation() {
	return attenuation;
}

float Light::getCone() {
	return cone;
}

void Light::lightGui(int n)
{
	if (ImGui::CollapsingHeader(("Light #" + std::to_string(n + 1)).c_str())) {
		ImGui::PushID(n);
		ImGui::Indent(6.0f);
		ImGui::Text("Type: "); ImGui::SameLine();
		ImGui::RadioButton("Point", &type, 0); ImGui::SameLine();
		ImGui::RadioButton("Directional", &type, 1); ImGui::SameLine();
		ImGui::RadioButton("Spot", &type, 2);
		//ty Amir for letting me know about &XMFloat4.x
		if (ImGui::CollapsingHeader("Diffuse Colour")) { ImGui::ColorPicker4(("Diffuse Colour Picker"), &diffuseColour.x); }
		if (ImGui::CollapsingHeader("Ambient Colour")) { ImGui::ColorPicker4(("Ambient Colour Picker"), &ambientColour.x); }
		if (ImGui::CollapsingHeader("Specular Colour")) { ImGui::ColorPicker4(("Specular Colour Picker"), &specularColour.x); }
		XMFLOAT3 pos; XMStoreFloat3(&pos, position);
		ImGui::SliderFloat3("Position", &pos.x, -100.0f, 100.0f);
		position = XMLoadFloat3(&pos);
		ImGui::SliderFloat3("Direction", &direction.x, -1.0f, 1.0f);
		ImGui::SliderFloat3("Attenuation", &attenuation.x, 0.0f, 1.0f);
		ImGui::SliderFloat("Range", &range, 0.0f, 500.0f);
		ImGui::SliderFloat("Cone Angle", &cone, 40.0f, 180.0f);
		if (ImGui::Button(("Remove Light #" + std::to_string(n + 1)).c_str())) { removalFlag = true; }
		ImGui::PopID();
		//ImGui::Unindent(6.0f);
	}
}
