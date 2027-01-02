#pragma once
#include "Application/Utils/AnimationPlayer.h"

// ボスのアニメーションタイプ
enum class BossAnimationType {
	kMove,   // 移動
	kRush,   // 突進
	kBreath, // ブレス
	kScream, // 叫ぶ

	kAppearance, // 登場
	kDeath,      // 撃破

	kMaxCount
};

/// <summary>
/// ボスのアニメーションの再生を管理するクラス
/// </summary>
class BossAnimator {
public:
	/// <summary>
	/// ボスのモデルと、種類ごとのアニメーションを設定する
	/// </summary>
	/// <param name="model">使用するモデル</param>
	/// <param name="animationManager">アニメーションの管理機能</param>
	BossAnimator(GameEngine::Model* model, GameEngine::AnimationManager* animationManager);

	/// <summary>
	/// 基本移動のアニメーションから再生を始める
	/// </summary>
	void Initialize();

	/// <summary>
	/// アニメーションの再生を進める
	/// </summary>
	void Update();

public:

	// アニメーションを設定
	void StartAnimation(BossAnimationType type, const std::string& animeName, bool isLoop = true);
	void StartAnimation(BossAnimationType type, const std::string& animeName, float maxTime, bool isLoop = true);

	// 停止
	void Stop();

	// 再生
	void Start();

	// 現在のアニメーションタイプ
	BossAnimationType GetCurrentType() const { return player_.GetCurrentType(); }

	// 描画で個体の姿勢を参照するためのアニメーターを取得
	GameEngine::Animator* GetAnimator() { return player_.GetAnimator(); }

private:
	// アニメーションの再生
	AnimationPlayer<BossAnimationType> player_;
};
