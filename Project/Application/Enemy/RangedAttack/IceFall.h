#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "IceMaterial.h"
#include "Collider.h"
#include "DestructibleObject.h"

class HealingHeart;

/// <summary>
/// ボスの氷柱攻撃で出現する、破壊できる氷柱
/// </summary>
class IceFall : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルと出現数の参照を受け取り、待機状態で当たり判定を設定する
	/// </summary>
	/// <param name="fractureModel">破壊用に分割したモデル</param>
	/// <param name="iceFallCurrentNum">現在出現している氷柱の数</param>
	IceFall(GameEngine::Model* fractureModel, int32_t& iceFallCurrentNum);

	/// <summary>
	/// デストラクタ。使い回すため、出現数の管理はStartとUpdateでおこなう
	/// </summary>
	~IceFall();

	// 初期化
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	/// <summary>
	/// 破壊する
	/// </summary>
	/// <param name="hitPos">当たった位置</param>
	/// <param name="hitDir">当たった方向</param>
	void Break(const Vector3& hitPos, const Vector3& hitDir);

	// 破壊されているか
	bool IsBreak() const { return isBreak_; }

	// 出現させる。withHeartがtrueの時は中にハートを入れる
	void Start(Vector3 pos, bool withHeart = false);

	// 中に入れるハートを設定
	void SetHeart(HealingHeart* heart) { heart_ = heart; }

	// ハートを入れられるか
	bool CanPutHeart() const;

	// 出現中の氷柱を消して待機状態に戻す
	void Stop();

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;

	// 破片のオブジェクト
	GameEngine::DestructibleObject destructibleObject_;

	// 現在の氷柱の数
	int32_t& iceFallCurrentNum_;

	// 球の当たり判定
	GameEngine::SphereCollider collider_;

	float timer_ = 0.0f;

	bool isEnterMoveActive_ = false;

	bool isBreak_ = false;

	// 中に入れる回復用のハート
	HealingHeart* heart_ = nullptr;
	// 今回の出現でハートが入っているか
	bool hasHeart_ = false;

private:

	// 半径
	float colliderRadius_ = 2.0f;

	float inMaxTime_ = 1.0f;

	float startPosY_ = -2.0f;
	float endPosY_ = 0.0f;

	// 破壊された時に与えるダメージ
	float breakDamage_ = 1000.0f;
	// 破壊された時にダメージを与える範囲
	float breakCraterRadius_ = 100.0f;
	// 破壊されてから消えるまでの時間
	float breakDisappearTime_ = 2.0f;

private:

	// 当たり判定
	void OnCollisionEnter([[maybe_unused]] const GameEngine::CollisionResult& result);

	// 入りの動き
	void EnterMove();
};