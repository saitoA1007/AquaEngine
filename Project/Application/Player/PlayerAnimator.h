#pragma once
#include "Application/Utils/AnimationPlayer.h"
#include "AttackLevel.h"

// プレイヤーのアニメーションタイプ
enum class PlayerAnimationType {
	kWalk,
	kAirMove,
	kRushAttack,
	kDownAttack,

	kMaxCount
};

// プレイヤーの拡縮アニメーションタイプ
enum class PlayerScaleAnimationType {
	kNone,    // なし
	kStretch, // 縦長
	kSquash,  // 横長
	kFallStretch, // 落下攻撃の落下中
	kLandSquash,  // 落下攻撃の着地
};

// 前方宣言
namespace GameEngine {
	class DebugParameter;
}

/// <summary>
/// プレイヤーのアニメーションの再生と、拡縮アニメーションを管理するクラス
/// </summary>
class PlayerAnimator {
public:
	/// <summary>
	/// プレイヤーのモデルと、種類ごとのアニメーションを設定する
	/// </summary>
	/// <param name="model">使用するモデル</param>
	/// <param name="animationManager">アニメーションの管理機能</param>
	PlayerAnimator(GameEngine::Model* model, GameEngine::AnimationManager* animationManager);

	/// <summary>
	/// 歩きのアニメーションを再生し、拡縮アニメーションを初期値に戻す
	/// </summary>
	void Initialize();

	/// <summary>
	/// アニメーションの再生と、拡縮アニメーションを進める
	/// </summary>
	void Update();

public:

	// アニメーションを設定
	void StartAnimation(PlayerAnimationType type, const std::string& animeName, bool isLoop = true);
	void StartAnimation(PlayerAnimationType type, const std::string& animeName, float maxTime, bool isLoop = true);

	// 停止
	void Stop();

	// 再生
	void Start();

	// 現在のアニメーションタイプ
	PlayerAnimationType GetCurrentType() const { return player_.GetCurrentType(); }

	// 描画で個体の姿勢を参照するためのアニメーターを取得
	GameEngine::Animator* GetAnimator() { return player_.GetAnimator(); }

	// パラメータを登録する
	void RegisterParameter(GameEngine::DebugParameter* param);

	/// <summary>
	/// 拡縮アニメーションを開始
	/// </summary>
	/// <param name="type">拡縮の種類</param>
	/// <param name="level">攻撃の強さで強さが変わる</param>
	void StartScaleAnimation(PlayerScaleAnimationType type, AttackLevel level);

	// 拡縮アニメーションを止めて元の大きさに戻す
	void StopScaleAnimation();

	// 現在の拡縮アニメーションの種類
	PlayerScaleAnimationType GetScaleAnimationType() const { return scaleAnimType_; }

	// 拡縮アニメーションによるスケールを取得
	const Vector3& GetScale() const { return scale_; }

private:

	// アニメーションの再生
	AnimationPlayer<PlayerAnimationType> player_;

	// 現在の拡縮アニメーション
	PlayerScaleAnimationType scaleAnimType_ = PlayerScaleAnimationType::kNone;
	// 拡縮アニメーションの経過時間
	float scaleAnimTimer_ = 0.0f;
	// 現在の拡縮アニメーションの倍率
	float scaleAnimStrength_ = 1.0f;
	// 拡縮アニメーションによるスケール
	Vector3 scale_ = { 1.0f,1.0f,1.0f };

	// 突進開始時の縦に伸びる量
	float rushStretchAmount_ = 0.35f;
	// 突進開始時の拡縮アニメーションの時間
	float rushStretchDuration_ = 0.35f;
	// 衝突時の横に潰れる量
	float rushSquashAmount_ = 0.4f;
	// 衝突時の拡縮アニメーションの時間
	float rushSquashDuration_ = 0.4f;
	// 拡縮アニメーションの揺れの回数
	float scaleAnimWobbleCount_ = 3.0f;
	// 突進の強さ(溜めレベル)ごとの拡縮の倍率
	float scaleAnimLevel1Factor_ = 0.5f;
	float scaleAnimLevel2Factor_ = 0.8f;
	float scaleAnimLevel3Factor_ = 1.2f;

	// 落下攻撃の落下中に縦に伸びる量
	float fallStretchAmount_ = 0.3f;
	// 落下中の縦長になる速さ
	float fallStretchSpeed_ = 15.0f;
	// 落下攻撃の着地時に横に潰れる量
	float landSquashAmount_ = 0.45f;
	// 落下攻撃の着地時の拡縮アニメーションの時間
	float landSquashDuration_ = 0.45f;

private:
	// 拡縮アニメーションの更新
	void UpdateScaleAnimation();
};