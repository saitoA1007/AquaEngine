#pragma once
#include "Math/Vector3.h"
#include "Math/Vector4.h"
#include "Math/Transform.h"
#include "Parameter/ParameterTypes.h"
#include <array>
#include <cstdint>

namespace GameEngine {

	// トレイルで保持できる最大の軌跡数
	inline constexpr uint32_t kMaxTrailLength = 32;

	// パーティクルデータ
	struct ParticleData {
		Transform transform; // srt要素
		Vector3 velocity; // 速度
		Vector4 color;  // 色
		Vector4 startColor;
		float lifeTime; // 生存時間
		float currentTime; // 現在の生存時間
		Vector3 dir; // 方向
		uint32_t textureHandle = 0; // テクスチャ

		Vector3 startSize;
		Vector3 startSpeed;
		Vector3 rotateVelocity; // 回転速度

		// トレイル
		std::array<Vector3, kMaxTrailLength> trailPositions{};
		uint32_t trailHead = 0;   // 次に書き込む位置
		uint32_t trailCount = 0;  // 記録済みの数
		float trailTimer = 0.0f;  // 記録間隔の計測

		// 新しい順にindex番目の軌跡位置を取得する
		const Vector3& GetTrailPosition(uint32_t index) const {
			return trailPositions[(trailHead + kMaxTrailLength - 1 - index) % kMaxTrailLength];
		}

		/// <summary>
		/// 寿命を過ぎているか。trueは生存中ではなく寿命切れを表す
		/// </summary>
		/// <returns>寿命を過ぎていればtrue</returns>
		bool IsAlive() const { return 1.0f <= currentTime; }
	};

	// GPU用のパーティクルデータ
	struct ParticleCS
	{
		Vector3 translate;
		Vector3 scale;
		float lifeTime;
		Vector3 velocity;
		float currentTime;
		Vector4 color;
	};
}
