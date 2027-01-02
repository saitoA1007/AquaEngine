#pragma once
#include <cstdint>
#include "Collider.h"

// プレイヤー陣営
static inline const uint32_t kCollisionAttributePlayer = 0b1;
// 敵陣営
static inline const uint32_t kCollisionAttributeEnemy = 0b1 << 1;
// 地形陣営
static inline const uint32_t kCollisionAttributeTerrain = 0b1 << 2;

/// <summary>
/// 当たり判定がもつID
/// </summary>
enum class CollisionTypeID : uint32_t {
	kDefault, // 通常
	kPlayer,  // プレイヤー
	kBoss,    // ボス
	kWall,    // 壁
	kGround,  // 地面
	kIceFall, // つらら
	kWind,    // ボスの風攻撃
	kHeart,   // 回復
	kBoundaryWall, // 移動範囲制限用の壁
};

/// <summary>
/// 当たり判定の陣営・当たる相手・種類・持ち主をまとめて設定する
/// 形（半径や大きさ）とコールバックは当たり判定ごとに設定する
/// </summary>
/// <param name="collider">設定する当たり判定</param>
/// <param name="attribute">自分の陣営（kCollisionAttributeXxx）</param>
/// <param name="mask">当たる相手の陣営</param>
/// <param name="typeId">衝突相手が自分を見分けるための種類</param>
/// <param name="owner">衝突相手が UserData::As で取り出す持ち主</param>
inline void SetupCollider(GameEngine::Collider& collider, uint32_t attribute, uint32_t mask,
	CollisionTypeID typeId, GameEngine::IGameObject* owner) {
	collider.SetCollisionAttribute(attribute);
	collider.SetCollisionMask(mask);

	// 衝突時に相手の種類と持ち主を判別できるよう、情報を持たせる
	GameEngine::UserData userData;
	userData.typeID = static_cast<uint32_t>(typeId);
	userData.object = owner;
	collider.SetUserData(userData);
}
