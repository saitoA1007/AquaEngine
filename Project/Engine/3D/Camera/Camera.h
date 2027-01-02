#pragma once
#include "Math/Matrix4x4.h"
#include "Math/Vector3.h"
#include "Math/Transform.h"
#include "Math/TransformationMatrix.h"
#include <d3d12.h>

namespace GameEngine {

	/// <summary>
	/// ビュー行列と射影行列を管理するカメラ
	/// </summary>
	class Camera {
	public:
		Camera() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Camera();

		/// <summary>
		/// 初期化
		/// </summary>
		/// <param name="transform">Scale,Rotate,Translate : 各型Vector3</param>
		/// <param name="clientWidth">画面横幅</param>
		/// <param name="clientHeight">画面縦幅</param>
		void Initialize(const Transform& transform, int clientWidth, int clientHeight);

		/// <summary>
		/// カメラの更新処理
		/// </summary>
		void Update();

		/// <summary>
		/// ワールド行列から更新処理をおこなう
		/// </summary>
		/// <param name="worldMatrix"></param>
		void UpdateFromWorldMatrix();

	public:

		/// <summary>
		/// カメラのワールド位置を取得する
		/// </summary>
		/// <returns></returns>
		Vector3 GetWorldPosition() const;

		/// <summary>
		/// ワールド行列を設定する
		/// </summary>
		/// <param name="worldMatrix"></param>
		void SetWorldMatrix(const Matrix4x4& worldMatrix) { worldMatrix_ = worldMatrix; }

		/// <summary>
		/// ワールド行列を取得
		/// </summary>
		/// <returns></returns>
		Matrix4x4 GetWorldMatrix() const { return worldMatrix_; }

		/// <summary>
		/// ビュー行列を取得、設定
		/// </summary>
		Matrix4x4 GetViewMatrix() const { return viewMatrix_; }
		void SetViewMatrix(const Matrix4x4& viewMatrix);

		/// <summary>
		/// カメラの描画範囲を設定
		/// </summary>
		/// <param name="fovY">視野</param>
		/// <param name="clientWidth">画面の横幅</param>
		/// <param name="clientHeight">縦幅</param>
		/// <param name="nearPlane">描画する最小の距離</param>
		/// <param name="farPlane">描画する最大の距離</param>
		void SetProjectionMatrix(float fovY, int clientWidth, int clientHeight, float nearPlane, float farPlane);

		/// <summary>
		/// 射影行列を取得
		/// </summary>
		Matrix4x4 GetProjectionMatrix() const { return projectionMatrix_; }

		/// <summary>
		/// ビュープロジェクション行列を設定
		/// </summary>
		/// <param name="vpMatrix"></param>
		void SetVPMatrix(const Matrix4x4& vpMatrix) { 
			vpMatrix_ = vpMatrix;
			gpuData_.vpMatrix = vpMatrix;
		}

		/// <summary>
		/// ビュープロジェクション行列を取得
		/// </summary>
		/// <returns></returns>
		Matrix4x4 GetVPMatrix() const { return vpMatrix_; }

		/// <summary>
		/// モデルをカメラ座標に変換する処理
		/// </summary>
		/// <param name="worldMatrix"></param>
		/// <returns></returns>
		Matrix4x4 MakeWVPMatrix(const Matrix4x4& worldMatrix);

		/// <summary>
		/// 別のカメラの内容を受け取る
		/// </summary>
		/// <param name="camera">別のカメラ</param>
		void SetCamera(const Camera& camera);

		// GPUに送るカメラのデータを取得する。描画時にフレーム用の領域へ書き込んで使う
		const CameraForGPU& GetGpuData() const { return gpuData_; }
	public:

		// カメラのトランスフォーム
		Transform transform_;

	private:
		// ワールド行列
		Matrix4x4 worldMatrix_;
		// ビュー行列
		Matrix4x4 viewMatrix_;
		// プロジェクション行列
		Matrix4x4 projectionMatrix_;
		// ビュープロジェクション行列
		Matrix4x4 vpMatrix_;
		Matrix4x4 wvpMatrix_;

		// GPUに送るカメラのデータ
		CameraForGPU gpuData_{};
	};
}