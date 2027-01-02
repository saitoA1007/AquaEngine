#pragma once
#include <numbers>
#include"Math/Vector2.h"
#include"Math/Vector3.h"
#include"Math/Vector4.h"
#include"Math/Matrix4x4.h"

#include"Math/Quaternion.h"

namespace GameEngine {

	namespace Math {

		// 度数法から弧度法へ変換する係数
		inline constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

		// 方向からオイラー回転を求める
		Vector3 DirectionToEuler(const Vector3& direction);

		// 2つのベクトルからなす角を求める
		float AngleBetweenRadians(const Vector3& v1, const Vector3& v2);

		// ワールドスクリーン座標変換(ワールド->スクリーン変換)
		Vector3 Project(const Vector3& worldPosition, const Vector2& viewport, const float& viewportWidth, const float& viewportHeight, const Matrix4x4& viewProjection);

		/// <summary>
		/// ワールド座標がカメラの後ろにあるか判定する
		/// </summary>
		/// <param name="pos">ワールド座標</param>
		/// <param name="viewMatrix">ビュー行列</param>
		/// <returns>カメラの後ろにあればtrue</returns>
		bool IsBehindCamera(const Vector3& pos, const Matrix4x4& viewMatrix);

		/// <summary>
		/// ワールド座標をスクリーン座標に変換する
		/// </summary>
		/// <param name="pos">ワールド座標</param>
		/// <param name="vpMatrix">ビュープロジェクション行列</param>
		/// <param name="screenWidth">画面の幅</param>
		/// <param name="screenHeight">画面の高さ</param>
		/// <returns>スクリーン座標</returns>
		Vector2 WorldToScreen(const Vector3& pos, const Matrix4x4& vpMatrix, float screenWidth, float screenHeight);

		// ラジアン角度から方向ベクトルを求める
		Vector3 PitchToDirection(float pitch);
		Vector3 YawToDirection(float yaw);
		Vector3 RollToDirection(float roll);

		// 最短経路で角度を補間する
		float LerpShortAngle(float a, float b, float t);

		// 補間した差分を求める
		float GetAngleDiff(float a, float b);

		// 0~360度の範囲に抑える
		float WrapAngle(float angle);

		// マウスの位置からレイの方向を取得
		Vector3 CalculateRayDirection(Vector2 mousePos, const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, float windowWidth, float windowHeight);

		// 最大値
		Vector3 Max(const Vector3& v1, const Vector3& v2);
		Vector4 Max(const Vector4& v1, const Vector4& v2);
		// 最小値
		Vector3 Min(const Vector3& v1, const Vector3& v2);
		Vector4 Min(const Vector4& v1, const Vector4& v2);

		/// <summary>
		/// ビルボードを適応させるためのworldMatrixを作成
		/// </summary>
		/// <param name="scale"></param>
		/// <param name="translate"></param>
		/// <param name="cameraMatrix"></param>
		/// <returns></returns>
		Matrix4x4 MakeBillboardMatrix(const Vector3& scale, const Vector3& translate, const Matrix4x4& cameraMatrix);
		Matrix4x4 MakeBillboardMatrix(const Vector3& scale, const Vector3& translate, float rotateZ, const Matrix4x4& cameraMatrix);

		/// <summary>
		/// 進行方向に傾けたビルボードのワールド行列を作成
		/// </summary>
		/// <param name="scale">拡縮</param>
		/// <param name="translate">位置</param>
		/// <param name="cameraMatrix">カメラのワールド行列</param>
		/// <param name="viewMatrix">ビュー行列</param>
		/// <param name="velocity">進行方向の速度</param>
		/// <param name="rotateZ">Z軸の回転</param>
		Matrix4x4 MakeDirectionalBillboardMatrix(const Vector3& scale, const Vector3& translate, const Matrix4x4& cameraMatrix, const Matrix4x4& viewMatrix, const Vector3& velocity, float rotateZ = 0.0f);

		// クウォータニオンによる回転行列を作成
		Matrix4x4 MakeWorldMatrixFromEulerRotation(const Vector3& position, const Vector3& rotateEuler, const Vector3& scale);

		/// <summary>
		/// カメラをターゲットの方向に向かせる
		/// </summary>
		/// <param name="eye">カメラの位置</param>
		/// <param name="center">ターゲットの位置</param>
		/// <param name="up">向き</param>
		/// <returns></returns>
		Matrix4x4 LookAt(const Vector3& eye, const Vector3& center, const Vector3& up);

		// rgbをhsvに変換
		Vector3 RGBtoHSV(const Vector3& rgb);

		// hsvをrgbに変換
		Vector3 HSVtoRGB(float h, float s, float v);
	}
}


