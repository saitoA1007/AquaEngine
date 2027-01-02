#include "pch.h"
#include"3D/Camera/Camera.h"
#include"Math/MyMath.h"
#include"Graphics/DirectX/CreateBufferResource.h"

using namespace GameEngine;

Camera::~Camera() {
	
}

void Camera::Initialize(const Transform& transform, int clientWidth, int clientHeight) {
	// Matrixの初期化
	transform_ = transform;
	worldMatrix_ = Matrix4x4::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);
	projectionMatrix_ = Matrix4x4::MakePerspectiveFovMatrix(0.45f, static_cast<float>(clientWidth) / static_cast<float>(clientHeight), 0.1f, 1000.0f);
	vpMatrix_ = viewMatrix_ * projectionMatrix_;


	// 単位行列を書き込んでおく
	gpuData_.worldPosition = GetWorldPosition();
	gpuData_.vpMatrix = Matrix4x4::MakeIdentity();
	gpuData_.mtxViewInv = Matrix4x4::MakeIdentity();
	gpuData_.mtxProjInv = Matrix4x4::MakeIdentity();
	gpuData_.viewMatrix = Matrix4x4::MakeIdentity();
	gpuData_.projectionMatrix = Matrix4x4::MakeIdentity();
}

void Camera::Update() {
	// ワールド行列の逆行列をビュー行列とし、射影行列と合成する
	worldMatrix_ = Matrix4x4::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);
	vpMatrix_ = viewMatrix_ * projectionMatrix_;

	gpuData_.worldPosition = GetWorldPosition();
	gpuData_.vpMatrix = vpMatrix_;
	gpuData_.mtxViewInv = worldMatrix_;
	gpuData_.mtxProjInv = Matrix4x4::Inverse(projectionMatrix_);
	gpuData_.viewMatrix = viewMatrix_;
	gpuData_.projectionMatrix = projectionMatrix_;
}

void Camera::UpdateFromWorldMatrix() {
	// 設定済みのワールド行列からビュー行列を求め、射影行列と合成する
	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);
	vpMatrix_ = viewMatrix_ * projectionMatrix_;

	gpuData_.worldPosition = GetWorldPosition();
	gpuData_.vpMatrix = vpMatrix_;
	gpuData_.mtxViewInv = worldMatrix_;
	gpuData_.mtxProjInv = Matrix4x4::Inverse(projectionMatrix_);
	gpuData_.viewMatrix = viewMatrix_;
	gpuData_.projectionMatrix = projectionMatrix_;
}

Matrix4x4 Camera::MakeWVPMatrix(const Matrix4x4& worldMatrix) {
	wvpMatrix_ = worldMatrix * (viewMatrix_ * projectionMatrix_);
	return wvpMatrix_;
}

void Camera::SetProjectionMatrix(float fovY, int clientWidth, int clientHeight, float nearPlane, float farPlane) {
	this->projectionMatrix_ = Matrix4x4::MakePerspectiveFovMatrix(fovY, static_cast<float>(clientWidth) / static_cast<float>(clientHeight), nearPlane, farPlane);
}

void Camera::SetViewMatrix(const Matrix4x4& viewMatrix) {
	this->viewMatrix_ = viewMatrix;
}

Vector3 Camera::GetWorldPosition() const {
	// ワールド座標を入れる変数
	Vector3 worldPos;
	// ワールド行列の平行移動成分を取得
	worldPos.x = worldMatrix_.m[3][0];
	worldPos.y = worldMatrix_.m[3][1];
	worldPos.z = worldMatrix_.m[3][2];
	return worldPos;
}

void Camera::SetCamera(const Camera& camera) {
	transform_ = camera.transform_;
	worldMatrix_ = camera.GetWorldMatrix();
	projectionMatrix_ = camera.GetProjectionMatrix();
	viewMatrix_ = camera.GetViewMatrix();
	vpMatrix_ = camera.GetVPMatrix();

	gpuData_.worldPosition = camera.GetWorldPosition();
	gpuData_.vpMatrix = vpMatrix_;
	gpuData_.mtxViewInv = worldMatrix_;
	gpuData_.mtxProjInv = Matrix4x4::Inverse(camera.GetProjectionMatrix());
	gpuData_.viewMatrix = camera.GetViewMatrix();
	gpuData_.projectionMatrix = camera.GetProjectionMatrix();
}