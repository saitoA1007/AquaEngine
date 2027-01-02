#pragma once
#include <array>
#include <vector>
#include "GameObject.h"
#include "Collider.h"
#include "ModelComponent.h"
#include "IceMaterial.h"
#include "BossStateCommon.h"
#include "Application/Utils/StateMachine.h"
#include "Application/Enemy/BattleAction/BossBattleActionBase.h"

#include "WorldTransforms.h"

// 前方宣言
namespace GameEngine {
	class GameObjectManager;
}
class BossRangedAttackManager;
class Player;

/// <summary>
/// ボス本体。状態の切り替え、体力、当たり判定を管理する
/// </summary>
class BossEnemy : public GameEngine::GameObject {
public:
	BossEnemy(GameEngine::Model* model, GameEngine::Model* eggModel, GameEngine::WorldTransform& playerWorld, GameEngine::AnimationManager* animationManager, BossRangedAttackManager* rangedAttackManager);
	~BossEnemy() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	/// <summary>
	/// ワールド行列を取得
	/// </summary>
	/// <returns></returns>
	GameEngine::WorldTransform& GetWorldTransform() { return modelComponent_.worldTransform_; }

	// 現在のHpを取得
	int32_t GetCurrentHp() const { return stateCommonData_.health.GetCurrentHp(); }

	// 最大Hpを取得
	int32_t GetMaxHp() const { return maxHp_; }

	// 現在の戦闘中の状態を朱徳
	BossBattleState GetBattleState() const;

	// 現在の状態を取得
	BossState GetBossState() const {
		return states_.GetCurrentKey();
	}

	// 卵が割れたか
	bool IsBreakEgg() const { return stateCommonData_.isBreakEgg; }

	// 入りの演出で叫び始めたか
	bool IsScream() const { return stateCommonData_.isScream; }

	// 入りの演出を飛ばす
	void SkipEnterMovie();

	// 撃破ムービーを開始する
	void StartDefeatMovie();

	// 撃破ムービーが終わったか
	bool IsDefeatMovieEnd() const { return stateCommonData_.isDefeatMovieEnd; }

	// プレイヤーを設定
	void SetPlayer(const Player* player) { player_ = player; }

	// 移動範囲に使うステージの半径を設定
	void SetStageRadius(float radius) { stateCommonData_.stageRadius = radius; }

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 卵モデル
	GameEngine::Model* eggModel_;

	// 氷のマテリアル
	std::vector<GameEngine::IceMaterial> iceMaterial_;

	// 球の当たり判定
	GameEngine::SphereCollider collider_;

	// 状態
	StateMachine<BossState, IState<>> states_;

	// 各状態で共有するデータ
	BossStateCommonData stateCommonData_;

	// ボスのアニメーション
	std::unique_ptr<BossAnimator> animator_;

	// 最大hp
	int32_t maxHp_ = 100;
	// 当たり判定
	float colliderRadius_ = 3.0f;
	// プレイヤーが落下攻撃中の当たり判定
	float attackDownColliderRadius_ = 5.0f;
	// 当たり判定のオフセット
	float colliderOffsetPosY_ = 0.0f;

	// プレイヤー
	const Player* player_ = nullptr;

	// 遠距離攻撃管理
	BossRangedAttackManager* rangedAttackManager_ = nullptr;

	// 音声
	uint32_t eggClackSH_ = 0;
	uint32_t bossDamagedSH_ = 0;
private:

	// 現在の当たり判定の半径を取得
	float GetCurrentColliderRadius() const;

	/// <summary>
	/// 当たり判定
	/// </summary>
	void OnCollisionEnter([[maybe_unused]] const GameEngine::CollisionResult& result);

	void OnCollisionStay([[maybe_unused]] const GameEngine::CollisionResult& result);
};