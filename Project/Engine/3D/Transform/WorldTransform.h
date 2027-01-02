#pragma once
#include "Math/Matrix4x4.h"
#include "Math/Transform.h"
#include "Math/TransformationMatrix.h"

namespace GameEngine {

	/// <summary>
	/// 単体描画用のワールド行列
	/// </summary>
	class WorldTransform {
	public:
		/// <summary>
		/// SRTを設定し、ワールド行列を作成する
		/// </summary>
		/// <param name="transform">拡縮、回転、位置</param>
		WorldTransform(const Transform& transform = {{1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f}});

		/// <summary>
		/// デストラクタ
		/// </summary>
		~WorldTransform();

		/// <summary>
		/// 初期化
		/// </summary>
		/// <param name="transform">Scale,Rotate,Translate : 各型Vector3</param>
		void Initialize(const Transform& transform);

		/// <summary>
		/// SRTを適応
		/// </summary>
		void UpdateTransformMatrix();

		/// <summary>
		/// 外部で作成した行列をワールド行列に設定する。親があれば親の行列を掛ける
		/// </summary>
		/// <param name="worldMatrix">設定する行列</param>
		void UpdateWorldMatrix(const Matrix4x4& worldMatrix);

	public:

		/// <summary>
		/// ワールド行列を設定する
		/// </summary>
		/// <param name="worldMatrix"></param>
		void SetWorldMatrix(const Matrix4x4& worldMatrix) { worldMatrix_ = worldMatrix; }

		/// <summary>
		/// ワールド行列を取得する
		/// </summary>
		/// <returns></returns>
		Matrix4x4 GetWorldMatrix() const { return worldMatrix_; }

		/// <summary>
		/// 親を設定
		/// </summary>
		/// <param name="parent"></param>
		void SetParent(const WorldTransform* parent){ parent_ = const_cast<WorldTransform*>(parent); }

		/// <summary>
		/// 親を取得
		/// </summary>
		/// <returns></returns>
		WorldTransform* GetParent() { return parent_; }

		/// <summary>
		/// ワールド座標を取得
		/// </summary>
		/// <returns></returns>
		Vector3 GetWorldPosition() const;

		/// <summary>
		/// WVP行列を作成
		/// </summary>
		/// <param name="VPMatrix"></param>
		void SetWVPMatrix(const Matrix4x4& localMatrix);

		/// <summary>
		/// GPUに送る行列を取得する。描画側がバインドの直前にフレーム用の領域へ書き込む
		/// </summary>
		const TransformationMatrix& GetGpuData() const { return gpuData_; }

	public:

		// SRT要素
		Transform transform_ = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };

	private:
		// コピー禁止
		WorldTransform(const WorldTransform&) = delete;
		WorldTransform& operator=(const WorldTransform&) = delete;

		// GPUに送る行列。描画側が描画のたびにフレーム用の領域へ書き込む
		TransformationMatrix gpuData_{};

		Matrix4x4 worldMatrix_;

		// 親
		WorldTransform* parent_ = nullptr;
	};
}