#include "pch.h"
#include"Editor/DebugCamera.h"
#include"Math/MyMath.h"
#include"Graphics/DirectX/CreateBufferResource.h"
#include<algorithm>

using namespace GameEngine;

DebugCamera::DebugCamera(Input* input) {
	input_ = input;
}

DebugCamera::~DebugCamera() {
	
}

void DebugCamera::Initialize(const Vector3& translate,int width, int height) {
	translate_ = translate;
	viewMatrix_ = Matrix4x4::Inverse(Matrix4x4::MakeAffineMatrix(scale_, rotate_, translate_));
	projectionMatrix_ = Matrix4x4::MakePerspectiveFovMatrix(0.45f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 1000.0f);
	rotateMatrix_ = LookAt(translate_, targetPos_, { 0.0f,1.0f,0.0f });

	// 単位行列を書き込んでおく
	gpuData_.worldPosition = translate_;
	gpuData_.vpMatrix = Matrix4x4::MakeIdentity();
	gpuData_.mtxViewInv = Matrix4x4::MakeIdentity();
	gpuData_.mtxProjInv = Matrix4x4::MakeIdentity();
	gpuData_.viewMatrix = Matrix4x4::MakeIdentity();
	gpuData_.projectionMatrix = Matrix4x4::MakeIdentity();

	// 球面座標系で移動
	translate_.x = targetPos_.x + distance_ * std::sinf(mouseMove_.y) * std::sinf(mouseMove_.x);
	translate_.y = targetPos_.y + distance_ * std::cosf(mouseMove_.y);
	translate_.z = targetPos_.z + distance_ * std::sinf(mouseMove_.y) * std::cosf(mouseMove_.x);
	// 回転行列に変換
	rotateMatrix_ = LookAt(translate_, targetPos_, { 0.0f,1.0f,0.0f });
	// ワールド行列
	worldMatrix_ = rotateMatrix_;
	worldMatrix_.m[3][0] = translate_.x;
	worldMatrix_.m[3][1] = translate_.y;
	worldMatrix_.m[3][2] = translate_.z;

	//worldMatrix_ = MakeTranslateMatrix(translate_);
	gpuData_.worldPosition = GetWorldPosition();
	// カメラの変更した内容を適用する処理
	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);
}

void DebugCamera::Update() {

	// シーン画面上でクリックを始めた場合は、カーソルが画面外に出ても操作を継続する
	if (isInputEnabled_ && (input_->TriggerMouse(1) || input_->TriggerMouse(2))) {
		isDragging_ = true;
	}
	if (!input_->PushMouse(1) && !input_->PushMouse(2)) {
		isDragging_ = false;
	}
	// 操作可能か
	const bool canOperate = isInputEnabled_ || isDragging_;

	if (canOperate) {
		// 中クリックで移動
		if (input_->PushMouse(2)) {

			// ターゲットの移動量
			Vector3 targetMove{ 0.0f,0.0f,0.0f };

			// X軸の移動
			if (input_->GetMouseDelta().x > 0.0f) { targetMove.x = -1.0f; }
			if (input_->GetMouseDelta().x < 0.0f) { targetMove.x = 1.0f; }
			// Y軸の移動
			if (input_->GetMouseDelta().y < 0.0f) { targetMove.y = -1.0f; }
			if (input_->GetMouseDelta().y > 0.0f) { targetMove.y = 1.0f; }

			// カメラの向き
			Vector3 forward = Vector3::Normalize(targetPos_ - translate_);
			// 上方向
			Vector3 up = { 0.0f, 1.0f, 0.0f };
			// 横方向
			Vector3 right = Vector3::Normalize(up.Cross(forward));
			// カメラから見てx,y軸に移動量を求める
			Vector3 moveVec = right * targetMove.x + up * targetMove.y;
			// ターゲットに加算
			targetPos_ += moveVec * kTargetSpeed;
		} else {

			// ホイールで距離を調整する
			distance_ -= input_->GetWheel() * 0.05f;
			distance_ = std::clamp(distance_, 0.5f, 500.0f);

			// 右クリックで回転する処理
			if (input_->PushMouse(1)) {
				mouseMove_ += input_->GetMouseDelta() * 0.05f;
			}
		}
	}

	// 球面座標系で移動
	translate_.x = targetPos_.x + distance_ * std::sinf(mouseMove_.y) * std::sinf(mouseMove_.x);
	translate_.y = targetPos_.y + distance_ * std::cosf(mouseMove_.y);
	translate_.z = targetPos_.z + distance_ * std::sinf(mouseMove_.y) * std::cosf(mouseMove_.x);
	
	// 回転行列に変換
	rotateMatrix_ = LookAt(translate_, targetPos_, {0.0f,1.0f,0.0f});

	// ワールド行列
	worldMatrix_ = rotateMatrix_;
	worldMatrix_.m[3][0] = translate_.x;
	worldMatrix_.m[3][1] = translate_.y;
	worldMatrix_.m[3][2] = translate_.z;

	gpuData_.worldPosition = GetWorldPosition();
	// カメラの変更した内容を適用する処理
	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);
	gpuData_.vpMatrix = GetVPMatrix();
	gpuData_.mtxViewInv = worldMatrix_;
	gpuData_.mtxProjInv = Matrix4x4::Inverse(projectionMatrix_);
	gpuData_.viewMatrix = viewMatrix_;
	gpuData_.projectionMatrix = projectionMatrix_;

	// 初期位置にリセットする
	if (canOperate && input_->PushKey(DIK_G) && input_->PushKey(DIK_LCONTROL)) {
		targetPos_ = { 0.0f,0.0f,0.0f };
		mouseMove_ = { 3.1f,1.0f };
		distance_ = 40.0f;
	}
}

Matrix4x4 DebugCamera::GetVPMatrix() {
	return viewMatrix_ * projectionMatrix_;
}

Matrix4x4 DebugCamera::GetRotateMatrix() {
	return rotateMatrix_;
}

Vector3 DebugCamera::GetWorldPosition() {
	// ワールド座標を入れる変数
	Vector3 worldPos;
	// ワールド行列の平行移動成分を取得
	worldPos.x = worldMatrix_.m[3][0];
	worldPos.y = worldMatrix_.m[3][1];
	worldPos.z = worldMatrix_.m[3][2];
	return worldPos;
}

Matrix4x4 DebugCamera::LookAt(const Vector3& eye, const Vector3& center, const Vector3& up) {
	Vector3 f = Vector3::Normalize(center - eye); // 前方向ベクトル
	Vector3 s = Vector3::Normalize(up.Cross(f)); // 右方向ベクトル
	Vector3 u = f.Cross(s); // 上方向ベクトル

	// 各軸を行に並べて回転行列を作る。平行移動は含めない
	Matrix4x4 result = { {
		{ s.x,  s.y, s.z, 0 },
		{ u.x,  u.y, u.z, 0 },
		{ f.x,  f.y, f.z, 0 },
		{ 0.0f, 0.0f, 0.0f, 1}
	} };
	return result;
}