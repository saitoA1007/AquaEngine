#pragma once
#include "GameObject.h"
#include "GameObjectManager.h"
#include "ParticleBehavior.h"
#include "ModelManager.h"
#include "TextureManager.h"
#include "Effect/PlayerHitAttackEffect.h"
#include "EffectsManager.h"

/// <summary>
/// プレイヤーに関するエフェクトの再生を管理するクラス
/// </summary>
class PlayerEffectManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// 必要なリソースを受け取り、各エフェクトを生成しておく
	/// </summary>
	/// <param name="objectManager">ゲームオブジェクトの管理機能</param>
	/// <param name="modelManager">モデルの管理機能</param>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="effectsManager">エフェクトの管理機能</param>
	PlayerEffectManager(GameEngine::GameObjectManager* objectManager, GameEngine::ModelManager* modelManager, GameEngine::TextureManager* textureManager,
		GameEngine::EffectsManager* effectsManager);

	~PlayerEffectManager() = default;

	// 初期化処理
	//void Initialize() override;
	//
	//// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	/// <summary>
	/// 指定した位置に、衝撃波と床のひび割れのエフェクトを出す
	/// </summary>
	/// <param name="pos">発生させる位置</param>
	void StartShockWave(Vector3 pos);

	// ヒットエフェクト
	void StartHitEffect(Vector3 pos, AttackLevel level);

	// 着地エフェクト
	void StartLandingEffect(Vector3 pos);

	// 落下エフェクト
	void StartDownAttackEffect(Vector3 pos, bool isActive);

	// チャージエフェクト
	void StartChargeEffect(Vector3 pos, Vector4 color, bool isActive);

	// 歩いた時のエフェクト
	void StartMoveEffect(Vector3 pos, Vector3 dir, bool isActive);

	/// <summary>
	/// 突進エフェクト
	/// </summary>
	/// <param name="parentMatrix">親にするプレイヤーのワールド行列</param>
	/// <param name="isActive">突進中か</param>
	void StartRushEffect(const Matrix4x4& parentMatrix, bool isActive);

	// ダメージを受けた時のエフェクト
	void StartDamageEffect(Vector3 pos);

	// 突進で壁に衝突した時の衝撃波のエフェクト
	void StartWallHitEffect(Vector3 pos);

	// 出ている全てのエフェクトを即座に消す
	void ClearAllEffects();

private:
	GameEngine::GameObjectManager* objectManager_ = nullptr;
	GameEngine::EffectsManager* effectsManager_ = nullptr;

	// 攻撃がヒットした時
	std::vector<std::unique_ptr<GameEngine::EffectObject>> playerHitAttackEffects_;

	// 落下エフェクト
	std::unique_ptr<GameEngine::EffectObject> downAttackEffect_;

	// 突進エフェクト
	std::unique_ptr<GameEngine::EffectObject> rushAttackEffect_;
	// 突進エフェクトの親行列
	Matrix4x4 rushParentMatrix_{};
	// 突進エフェクトを出しているか
	bool isRushEffectActive_ = false;

	// ダメージを受けた時のエフェクト
	std::unique_ptr<GameEngine::EffectObject> hitEffect_;

	// 突進で壁に衝突した時の衝撃波
	std::vector<std::unique_ptr<GameEngine::EffectObject>> wallHitEffects_;

	// 突進開始時の空気の渦とリング
	std::unique_ptr<GameEngine::EffectObject> rushStartEffect_;
	// 突進開始時の姿勢
	Matrix4x4 rushStartMatrix_{};
	// 突進開始時の足元の土煙
	std::unique_ptr<GameEngine::EffectObject> rushStartDustEffect_;
	// 土煙を出す高さ
	float rushStartDustHeight_ = 0.3f;

	// 突進中の空気を切る線のパーティクル
	GameEngine::ParticleBehavior* rushWindEffect_ = nullptr;
	// 空気を切る線をプレイヤーの前方のどれだけ先に出すか
	float rushWindForwardOffset_ = 3.0f;

	// チャージエフェクト
	GameEngine::ParticleBehavior* chargeEffect_;
	// チャージエフェクトの親行列
	Matrix4x4 chargeParentMatrix_{};

	GameEngine::Model* shockModel_ = nullptr;
	GameEngine::Model* planeXZmodel_ = nullptr;
	GameEngine::Model* planeXYmodel_ = nullptr;

	uint32_t shockGH_ = 0;
	uint32_t dissolveNoiseGH_ = 0;

	uint32_t blastGH_ = 0;

	uint32_t crackGH_ = 0;
	uint32_t dissolveCrackGH_ = 0;

	GameEngine::ParticleBehavior* blastEffect_ = nullptr;
	GameEngine::ParticleBehavior* afterEffect_ = nullptr;

	float timer_ = 1.0f;
	float afterTimer_ = 1.0f;

	// ヒット演出
	PlayerHitAttackEffect* playerHitAttackEffect_ = nullptr;

	// 着地パーティクル
	GameEngine::ParticleBehavior* landingEffect_ = nullptr;

	// 歩いた時のパーティクル
	GameEngine::ParticleBehavior* moveEffect_ = nullptr;
};