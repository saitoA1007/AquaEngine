#pragma once
#include "GameObject.h"
#include "GameObjectManager.h"
#include "Model.h"
#include "Application/Enemy/RangedAttack/WindAttack.h"
#include "DebugParameter.h"

// 前方宣言
namespace GameEngine {
	class TextureManager;
	class Camera;
	class ParticleBehavior;
}
class IceFall;
class HealingHeart;
class Player;

/// <summary>
/// ボスの遠距離攻撃(氷柱、風、突進の演出)を生成、管理するクラス
/// </summary>
class BossRangedAttackManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// 遠距離攻撃に使うモデルを受け取り、氷柱と風を生成しておく
	/// </summary>
	/// <param name="objectManager">ゲームオブジェクトの管理機能</param>
	/// <param name="iceFallModel">氷柱のモデル</param>
	/// <param name="iceFallFractureModel">破壊用に分割した氷柱のモデル</param>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="windModel">風のパーティクルのモデル</param>
	/// <param name="rushModel">突進のパーティクルのモデル</param>
	/// <param name="heartModel">回復ハートのモデル</param>
	BossRangedAttackManager(GameEngine::GameObjectManager* objectManager, GameEngine::Model* iceFallModel, GameEngine::Model* iceFallFractureModel,
		GameEngine::TextureManager* textureManager, GameEngine::Model* windModel, GameEngine::Model* rushModel, GameEngine::Model* heartModel);

	~BossRangedAttackManager() = default;

	// 更新処理
	void Update() override;
	
public:

	// ハートを入れるか判定するためにプレイヤーを設定
	void SetPlayer(const Player* player) { player_ = player; }

	/// <summary>
	/// 氷柱攻撃
	/// </summary>
	/// <param name="rangeRadius">生成範囲</param>
	/// <param name="minDistance">最小の離れる距離</param>
	/// <param name="iceFallNum">生成する数</param>
	/// <param name="iceFallMaxNum">最大の数。kIceFallPoolSizeを超える分は無視される</param>
	/// <param name="maxIter">試行回数</param>
	void StartIceFall(float rangeRadius, float minDistance, int iceFallNum, int iceFallMaxNum, int maxIter);

	/// <summary>
	/// 風攻撃
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="startDir">最初の方向</param>
	/// <param name="endDir">最後の方向</param>
	void StartWind(Vector3 pos, Vector3 startDir, Vector3 endDir, float maxTime);

	/// <summary>
	/// 突進攻撃
	/// </summary>
	/// <param name="pos"></param>
	/// <param name="dir"></param>
	void SetRush(Vector3 pos, Vector3 dir, bool isActive);

	/// <summary>
	/// 出ている遠距離攻撃を全て止める
	/// </summary>
	void Reset();

private:
	// あらかじめ用意しておく氷柱の数。同時に出せる数の上限にもなる
	static constexpr int32_t kIceFallPoolSize = 6;

	GameEngine::GameObjectManager* objectManager_ = nullptr;

	GameEngine::Model* iceFallModel_ = nullptr;
	GameEngine::Model* iceFallFractureModel_ = nullptr;

	// 氷柱の現在の数
	int32_t currentIceFallNum_ = 0;

	// 風の攻撃演出
	WindAttack* windAttack_ = nullptr;

	// 突進パーティクル
	GameEngine::ParticleBehavior* rushParticle_ = nullptr;

	// 氷柱攻撃
	std::vector<IceFall*> iceFalls_;

	// 氷柱の中に入れる回復用のハート
	std::vector<HealingHeart*> hearts_;

	// プレイヤー
	const Player* player_ = nullptr;

	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// プレイヤーのHpが減っている時に、氷柱にハートが入る確率(0~1)
	float heartChance_ = 0.3f;
	// 1回の氷柱攻撃でハートを入れる最大の数
	int32_t heartMaxNumPerAttack_ = 1;

private:
	// 今出す氷柱にハートを入れるか
	bool ShouldPutHeart(int32_t putCount) const;
};