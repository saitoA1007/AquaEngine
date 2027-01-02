#pragma once
#include <algorithm>
#include <array>
#include "AttackLevel.h"
#include "PlayerActionBase.h"
#include "Application/Utils/Health.h"

// プレイヤーの状態
class PlayerStatus : public PlayerActionBase {
public:
	/// <summary>
	/// ダメージ後のクールタイムを進める
	/// </summary>
	void Update() override;

	// 状態をリセットする
	void Reset() override;

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

public:

	// ダメージを受ける。クールタイム中は受けずに false を返す
	bool TakeDamage(int32_t damage) { return health_.TakeDamage(damage, coolTime_); }

	// 回復する
	bool Heal(int32_t amount) { return health_.Heal(amount); }

	// 現在Hp
	int32_t GetCurrentHp()const { return health_.GetCurrentHp(); }

	// 最大Hp
	int32_t GetMaxHp()const { return health_.GetMaxHp(); }

	// ダメージ後のクールタイム中か
	bool IsCoolActive() const { return health_.IsInvincible(); }

	// クールタイム中の点滅で非表示にするか
	bool IsBlinkHidden() const;

	// 体力をリセット
	void ResetHp() { health_.Reset(maxHp_); }

protected:
	/// <summary>
	/// 体力を最大値に戻す
	/// </summary>
	void OnInitialize() override;

private:

	int32_t maxHp_ = 3;

	float coolTime_ = 2.0f;

	// クールタイム中の点滅間隔
	float blinkInterval_ = 0.08f;

private:
	// 体力とダメージ後のクールタイム
	Health health_;
};

// プレイヤーが常に受ける物理
class PlayerPhysics : public PlayerActionBase {
public:
	/// <summary>
	/// 重力を速度に適応し、落下中は空中のアニメーションに切り替える
	/// </summary>
	void Update() override;

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

	// 落下の最大速度を取得
	float GetMaxFallSpeed() const { return kMaxFallSpeed; }

private:
	// 落下速度の上限
	static constexpr float kMaxFallSpeed = 2.0f;
	// 落下加減速量
	float fallAcceleration_ = -9.6f;
};

// 移動アクション
class PlayerMoveAction : public PlayerActionBase {
public:
	// 入力
	void ProcessInput() override;

	// カメラ基準のベクトルを更新する
	void UpdateCameraBasis(const Matrix4x4& cameraWorldMatrix);

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

private:
	// 地上の移動速度
	float groundMaxMoveSpeed_ = 16.0f;
	// 空中の移動速度
	float airMaxMoveSpeed_ = 16.0f;
	// 地上での加速量
	float groundAcceleration_ = 8.0f;
	// 空中での加速量
	float airAcceleration_ = 2.0f;
	// 地上での減速量
	float groundDeceleration_ = 2.0f;
	// 空中での減速量
	float airDeceleration_ = 1.0f;
private:

	// カメラ基準
	Vector3 cameraForwardXZ_ = { 0.0f,0.0f,1.0f };
	Vector3 cameraRightXZ_ = { 1.0f,0.0f,0.0f };

private:

	/// <summary>
	/// 現在の値を目標値へ、maxDeltaを超えない範囲で近づける
	/// </summary>
	/// <param name="current">現在の値</param>
	/// <param name="target">目標値</param>
	/// <param name="maxDelta">変化量の上限</param>
	float MoveTowards(float current, float target, float maxDelta);
};

// 突進アクション
class PlayerAttackRushAction : public PlayerActionBase {
public:
	/// <summary>
	/// 突進の溜めの開始と、突進の発動の入力を処理する
	/// </summary>
	void ProcessInput() override;

	/// <summary>
	/// 溜め時間の計測と突進中の移動を更新する
	/// </summary>
	void Update() override;

	// 状態をリセットする
	void Reset() override;

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

	// 突進の最大速度を取得
	float GetRushMaxSpeed() const { return  rushMaxSpeed_; }

	// 突進の溜めレベルを取得
	AttackLevel GetRushChargeLevel() const { return rushChargeLevel_; }

protected:
	/// <summary>
	/// 突進で使う音を取得する
	/// </summary>
	void OnInitialize() override;

private:
	// 溜めている時のエフェクトの色
	static constexpr std::array<Vector4, kAttackLevelCount> kRushChargeColors = { {
		{ 0.88f,1.0f,0.0f,1.0f },
		{ 1.0f,0.6f,0.0f,1.0f },
		{ 1.0f,0.09f,0.0f,1.0f },
	} };

private:

	// 突撃最大速度
	float rushMaxSpeed_ = 32.0f;
	// 突進溜め最大時間
	float rushChargeMaxTime_ = 2.0f;
	// 突進の強さLv2になるまでの時間の割合
	float rushChargeLevel2Ratio_ = 0.5f;
	// 突進の強さLv3になるまでの時間の割合
	float rushChargeLevel3Ratio_ = 1.0f;
	// 突進時クールタイム（秒。硬直終了後に次の突進が可能になるまでの時間）
	float rushCooldownTime_ = 0.5f;

	// 突撃の強さ
	float rushStrengthLevel1_ = 0.5f;
	float rushStrengthLevel2_ = 0.8f;
	float rushStrengthLevel3_ = 1.0f;

	// 突進している時の時間
	float rushMaxTime_ = 2.0f;

	// この速さ以下になったら突進を終了して通常状態に戻る
	float rushStopSpeed_ = 1.0f;

private:
	float chargeTimer_ = 0.0f;
	Vector3 rushDirection_;
	AttackLevel rushChargeLevel_ = AttackLevel::kNone;

	float rushTimer_ = 0.0f;
	float coolTime_ = 0.0f;

	// チャージする音
	uint32_t rushChargeSH_ = 0;
	// 突進する音(Lv1~Lv3)
	uint32_t rushLv1SH_ = 0;
	uint32_t rushLv2SH_ = 0;
	uint32_t rushLv3SH_ = 0;

private:

	// 溜めた時間の割合から突進のレベルを求める
	AttackLevel CalcChargeLevel() const;
};

// 跳ね返りアクション
class PlayerBounceAction : public PlayerActionBase {
public:
	/// <summary>
	/// 跳ね返りによる上昇が終わったか、別の状態に移ったら解除する
	/// </summary>
	void Update() override;

	// 状態をリセットする
	void Reset() override;

	// 壁に衝突した時の跳ね返り
	void WallBounce(Vector3& pos, const Vector3& bounceDirection, const float& penetrationDepth, const float rushMaxSpeed, bool canBounceUp = true);

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

	/// <summary>
	/// 壁に衝突したかのフラグを取得、設定
	/// </summary>
	/// <returns>壁に衝突していればtrue</returns>
	bool IsHitWall() const { return isHitWall_; }
	void SetIsHitWall(bool isHitWall) { isHitWall_ = isHitWall; }

	// 突進で壁に衝突して上昇中か
	bool IsBounceRising() const { return isBounceRising_; }

	// 突進で壁に衝突した瞬間の速さの割合を取得
	float GetHitSpeedRatio() const { return hitSpeedRatio_; }

protected:
	/// <summary>
	/// 跳ね返りで使う音を取得する
	/// </summary>
	void OnInitialize() override;

private:
	// 跳ね上がり後の高さ
	float wallBounceUpSpeed_ = 10.0f;
	// 跳ね上がり後の壁から離れる距離
	float wallBounceAwaySpeed_ = 5.0f;

	// 速さに応じた跳ね返りの倍率の最低値
	float wallBounceMinSpeedFactor_ = 0.5f;
	// 速さに応じた跳ね返りの倍率の最大値
	float wallBounceMaxSpeedFactor_ = 1.5f;

	// 突進の時の壁に衝突した際の跳ね返り倍率
	float wallBounceReflectFactor_ = 1.0f;
	// 通常の時の壁に衝突した際の跳ね返り倍率
	float wallHitReflectFactor_ = 0.2f;

	// 壁のヒットフラグ
	bool isHitWall_ = false;

	// 突進で壁に衝突して上昇中か
	bool isBounceRising_ = false;

	// 突進で壁に衝突した瞬間の速さの割合
	float hitSpeedRatio_ = 0.0f;

	// 空中の移動音
	uint32_t airMotionSH_ = 0;
	// 突進で壁に当たった時の音
	uint32_t reflectSH_ = 0;
};

// 急降下攻撃アクション
class PlayerAttackDownAction : public PlayerActionBase {
public:
	/// <summary>
	/// 空中での落下攻撃の入力を処理する
	/// </summary>
	void ProcessInput() override;

	/// <summary>
	/// 落下攻撃の準備、落下、着地後の硬直を更新する
	/// </summary>
	void Update() override;

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param) override;

	// 落下の最大速度
	float GetAttackDownMaxSpeed()const { return attackDownMaxSpeed_; }

	/// <summary>
	/// 落下攻撃の攻撃力を取得
	/// </summary>
	float GetAttackDownPower() const { return attackDownPower_; }

	// 着地して槍が地面に刺さった状態を開始する
	void StartLandStuck();

	// 攻撃のレベル
	AttackLevel GetPowerLevel() const {
		float diff = attackDownPower_ - attackDownMinPower_;
		float ratio = diff / attackDownMaxPower_;

		if (ratio > kPowerLevel3Ratio) {
			return AttackLevel::kLevel3;
		} else if (ratio > kPowerLevel2Ratio) {
			return AttackLevel::kLevel2;
		}
		return AttackLevel::kLevel1;
	}

protected:
	/// <summary>
	/// 落下攻撃で使う音を取得する
	/// </summary>
	void OnInitialize() override;

private:
	// 攻撃のレベルがLv2になる攻撃力の割合
	static constexpr float kPowerLevel2Ratio = 0.4f;
	// 攻撃のレベルがLv3になる攻撃力の割合
	static constexpr float kPowerLevel3Ratio = 0.7f;

	// 落下前の硬直時間
	float attackPreDownTime_ = 0.3f;
	// 落下攻撃の最大落下速度
	float attackDownMaxSpeed_ = 30.0f;
	// 落下攻撃の最低攻撃力
	float attackDownMinPower_ = 1.0f;
	// 落下攻撃の最大攻撃力
	float attackDownMaxPower_ = 10.0f;
	// 最大攻撃力に達するまでの落下距離
	float attackDownDistanceToMax_ = 5.0f;
	// 急降下準備中の上昇量
	float attackDownPrepareRise_ = 20.0f;

	// 落下攻撃の加速度
	float attackDownAcceleration_ = -70.0f;

	// 着地後に槍が刺さったまま動けない時間
	float attackDownLandStuckTime_ = 0.5f;

private:
	// 空中の移動音
	uint32_t airMotionSH_ = 0;

	// 攻撃の強さ
	float attackDownPower_ = 0.0f;

	bool isAttackDownPrepping_ = true;
	float attackDownPrepareTimer_ = 0.0f;

	// 着地後に槍が刺さっている経過時間
	float landStuckTimer_ = 0.0f;
};
