#pragma once
#include "Math/Vector3.h"
#include "Collision/UserData.h"

namespace GameEngine {

	/// <summary>
	/// 衝突判定の結果
	/// </summary>
	struct CollisionResult {
		bool isHit = false; // 衝突判定
		Vector3 contactPosition = { 0.0f,0.0f,0.0f }; // 接触位置
		Vector3 contactNormal = {0.0f,0.0f,0.0f}; // 接触法線
		float penetrationDepth = 0.0f; // 侵入深度

		// ユーザーが持つデータ
		UserData userData;
	};
}