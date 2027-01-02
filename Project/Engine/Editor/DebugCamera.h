#pragma once
#include "Math/Vector3.h"
#include "Math/Matrix4x4.h"
#include "Math/TransformationMatrix.h"
#include <d3d12.h>
#include "Input/Input.h"

namespace GameEngine {

	/// <summary>
	/// デバック時にシーンを自由に見て回るためのカメラ
	/// </summary>
	class DebugCamera {
	public:
		/// <summary>
		/// 入力機能を受け取る
		/// </summary>
		/// <param name="input">入力機能</param>
		DebugCamera(Input* input);

		/// <summary>
		/// デストラクタ
		/// </summary>
		~DebugCamera();

		/// <summary>
		/// 初期化
		/// </summary>
		/// <param name="translate">カメラ座標</param>
		/// <param name="width">画面横幅</param>
		/// <param name="height">画面縦幅</param>
		void Initialize(const Vector3& translate, int width, int height);

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update();

	public:

		/// <summary>
		/// ビュープロジェクション行列を取得
		/// </summary>
		Matrix4x4 GetVPMatrix();

		/// <summary>
		/// ビュー行列を取得
		/// </summary>
		Matrix4x4 GetViewMatrix() { return viewMatrix_; }

		/// <summary>
		/// 射影行列を取得
		/// </summary>
		Matrix4x4 GetProjectionMatrix() { return projectionMatrix_; }

		/// <summary>
		/// 回転行列を取得
		/// </summary>
		Matrix4x4 GetRotateMatrix();

		/// <summary>
		/// ワールド行列を取得
		/// </summary>
		Matrix4x4 GetWorldMatrix() const { return worldMatrix_; }

		/// <summary>
		/// ワールド座標を取得
		/// </summary>
		Vector3 GetWorldPosition();

		/// <summary>
		/// カメラの注視点の位置を取得
		/// </summary>
		/// <returns></returns>
		Vector3 GetTargetPosition() const { return targetPos_; }

		/// <summary>
		/// カメラをターゲットの方向に向かせる
		/// </summary>
		/// <param name="eye">カメラの位置</param>
		/// <param name="center">ターゲットの位置</param>
		/// <param name="up">向き</param>
		/// <returns></returns>
		Matrix4x4 LookAt(const Vector3& eye, const Vector3& center, const Vector3& up);

		// GPUに送るカメラのデータを取得する。描画時にフレーム用の領域へ書き込んで使う
		const CameraForGPU& GetGpuData() const { return gpuData_; }

		/// <summary>
		/// 入力を受け付けるかを設定
		/// </summary>
		/// <param name="isEnabled"></param>
		void SetIsInputEnabled(bool isEnabled) { isInputEnabled_ = isEnabled; }

	private:
		Input* input_ = nullptr;

		// 入力を受け付けるか
		bool isInputEnabled_ = true;
		// シーン画面上でドラッグ操作を開始したか
		bool isDragging_ = false;

		// 拡縮
		Vector3 scale_ = { 1.0f,1.0f,1.0f };
		// X,Y,Z軸回りのローカル座標角
		Vector3 rotate_ = { 0.0f,0.0f,0.0f };
		// ローカル座標
		Vector3 translate_ = { 0.0f,0.0f,-10.0f };
		// ワールド行列
		Matrix4x4 worldMatrix_;
		// ビュー行列
		Matrix4x4 viewMatrix_;
		// 射影行列
		Matrix4x4 projectionMatrix_;

		// 累積回転行列
		Matrix4x4 rotateMatrix_;

		// マウスの移動量
		Vector2 mouseMove_{3.1f,1.0f};

		// 目標となる座標
		Vector3 targetPos_ = { 0.0f,0.0f,0.0f };

		// 距離
		float distance_ = 40.0f;

		// ターゲットを動かす速度
		static inline const float kTargetSpeed = 0.5f;

		// GPUに送るカメラのデータ
		CameraForGPU gpuData_{};
	};
}